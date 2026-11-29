// appimage.cpp - the AppImage (tools/package_appimage.sh) installing itself, Linux only. At its first start from a
// download folder the launcher offers two things (core.cpp appimage_questions):
//   - taking over a tar.gz install of the launcher that is already there (the folder its menu entry starts): the
//     AppImage's data folder becomes a link to that folder, so its imports, games and settings are used as they are
//     (nothing is copied, no path in them changes);
//   - installing: the AppImage moves to ~/Applications/UCMR_linux.AppImage (where AppImage tools look for them) and
//     starts from there, so its menu entry (shortcuts.cpp menu_entry, which follows $APPIMAGE) doesn't depend on the
//     download folder. Asked once (<user>/appimage-install.txt).
// Both start the AppImage again once the launcher has closed (restart below, which the AppImage's update uses too).
#ifndef _WIN32

#include "appimage.h"
#include "json.h"
#include "native.h"
#include "port.h"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <unistd.h>

extern char **environ;   // the environment the restart starts from

namespace appimage {

namespace fs = std::filesystem;

std::string running() {
    std::string image, data;
    std::error_code ec;
    if (!port::env("APPIMAGE", image) || image.empty() || image[0] != '/' || !port::env("UNCHARTED_DATA_ROOT", data) ||
        data.empty() || data[0] != '/' || !fs::is_regular_file(port::path_utf8(image), ec))
        return "";
    const fs::path real = fs::canonical(port::path_utf8(image), ec);
    return ec ? image : real.string();
}

bool restart(const std::string &image, std::string &error) {
    // the running image's library folders (below $APPDIR, which is gone once it ends) leave the library path
    std::string appdir, paths, kept;
    port::env("APPDIR", appdir);
    port::env("LD_LIBRARY_PATH", paths);
    for (size_t at = 0; at <= paths.size();) {
        size_t end = paths.find(':', at);
        if (end == std::string::npos) end = paths.size();
        const std::string p = paths.substr(at, end - at);
        if (!p.empty() && (appdir.empty() || p.compare(0, appdir.size(), appdir) != 0)) kept += (kept.empty() ? "" : ":") + p;
        at = end + 1;
    }
    port::Spawn s;
    s.argv = {"/bin/sh", "-c", "while kill -0 \"$0\" 2>/dev/null; do sleep 0.2; done; exec \"$1\"",
              std::to_string(getpid()), image};
    s.set_env = true;
    for (char **e = environ; *e; ++e) {
        const std::string v = *e;
        if (v.compare(0, 16, "LD_LIBRARY_PATH=") != 0) s.env.push_back(v);
    }
    if (!kept.empty()) s.env.push_back("LD_LIBRARY_PATH=" + kept);
    s.out = port::Spawn::null;
    s.own_group = true;
    port::Child child;
    return port::spawn(s, child, error);
}

}  // namespace appimage

namespace {

namespace fs = std::filesystem;
using json::Value;

int give(const std::string &s, char *out, int cap) {
    if ((int)s.size() + 1 > cap) return -(int)(s.size() + 1);
    std::memcpy(out, s.c_str(), s.size() + 1);
    return 0;
}

fs::path home() {
    std::string h;
    return port::env("HOME", h) && !h.empty() && h[0] == '/' ? fs::path(h) : fs::path();
}

// $XDG_DATA_HOME, else ~/.local/share (as shortcuts.cpp data_home)
fs::path data_home() {
    std::string data;
    if (port::env("XDG_DATA_HOME", data) && !data.empty() && data[0] == '/') return data;
    const fs::path h = home();
    return h.empty() ? h : h / ".local" / "share";
}

bool read_file(const fs::path &file, std::string &out) {
    std::ifstream f(file, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return !f.bad();
}

bool inside(const fs::path &dir, const fs::path &p) {   // p is dir or below it
    auto d = dir.begin(), q = p.begin();
    for (; d != dir.end() && q != p.end(); ++d, ++q)
        if (*d != *q) return false;
    return d == dir.end() || (d->empty() && std::next(d) == dir.end());
}

// where installing puts the AppImage
fs::path install_target() {
    const fs::path h = home();
    return h.empty() ? h : h / "Applications" / "UCMR_linux.AppImage";
}

// Installing is offered for an AppImage somewhere in the home folder that is not already a place for programs
// (~/Applications, where AppImageLauncher puts them, ~/AppImages, Gear Lever's, ~/.local/bin, ~/bin), and not for
// one outside the home folder (/opt: installed already).
bool offer_install(const fs::path &image) {
    std::error_code ec;
    const fs::path dir = image.parent_path(), h = home().empty() ? fs::path() : fs::weakly_canonical(home(), ec);
    if (h.empty() || !inside(h, dir)) return false;
    for (const fs::path &place : {h / "Applications", h / "AppImages", h / ".local" / "bin", h / "bin"})
        if (fs::equivalent(dir, place, ec)) return false;
    return true;
}

// a value of a desktop entry key, its escapes undone (\s \n \t \r \\)
std::string entry_value(const std::string &v) {
    std::string o;
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i] != '\\' || i + 1 == v.size()) { o += v[i]; continue; }
        const char c = v[++i];
        o += c == 's' ? ' ' : c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
    }
    return o;
}

// A tar.gz install of the launcher whose data this AppImage can use: the folder the launcher's menu entry starts in
// (Path=), when it holds the package's start script and a launcher.json, and only while the AppImage's data folder
// is new (no launcher.json in it yet, and not a link already). "" otherwise.
fs::path other_install(const fs::path &data) {
    std::error_code ec;
    if (fs::exists(data / "launcher.json", ec) || fs::is_symlink(data, ec)) return {};
    const fs::path dh = data_home();
    std::string text;
    if (dh.empty() || !read_file(dh / "applications" / "UCMR_Launcher.desktop", text)) return {};
    fs::path folder;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        if (text.compare(at, 5, "Path=") == 0) folder = entry_value(text.substr(at + 5, end - at - 5));
        at = end + 1;
    }
    if (folder.empty() || !folder.is_absolute() || !fs::is_regular_file(folder / "UCMR_Launcher", ec) ||
        !fs::is_regular_file(folder / "launcher.json", ec) || fs::equivalent(folder, data, ec))
        return {};
    return folder;
}

const char *const ASKED = "appimage-install.txt";

Value offer(const fs::path &data, const fs::path &user) {
    Value out = Value::object();
    const std::string image = appimage::running();
    std::error_code ec;
    // nothing for a portable AppImage: UCMR_data beside it keeps its data, and it stays where it is
    if (image.empty() || fs::equivalent(data, port::path_utf8(image).parent_path() / "UCMR_data", ec)) return out;
    const fs::path folder = other_install(data);
    if (!folder.empty()) out.set("takeover", Value::text(folder.string()));
    const fs::path target = install_target();
    if (!fs::exists(user / ASKED, ec) && !target.empty() && offer_install(port::path_utf8(image))) {
        out.set("install", Value::text(target.string()));
        out.set("replaces", Value::boolean(fs::exists(target, ec)));
    }
    return out;
}

void remember(const fs::path &user, bool yes) {
    std::error_code ec;
    fs::create_directories(user, ec);
    std::ofstream f(user / ASKED, std::ios::binary | std::ios::trunc);
    f << "The launcher asked once whether to install this AppImage in ~/Applications (" << (yes ? "yes" : "no")
      << "); delete this file to be asked again at the next start.\n";
}

std::string error_text(const std::error_code &ec, const fs::path &p) { return ec.message() + ": '" + p.string() + "'"; }

// Moves the running AppImage to install_target (one rename; a copy when ~/Applications is on another file system),
// executable, and starts it from there once the launcher has closed. "" when done, else why not (it stays where it is).
std::string install(const fs::path &user) {
    remember(user, true);
    const std::string image = appimage::running();
    const fs::path target = install_target();
    if (image.empty() || target.empty()) return "This launcher doesn't run from an AppImage.";
    std::error_code ec;
    fs::create_directories(target.parent_path(), ec);
    if (ec) return error_text(ec, target.parent_path());
    if (fs::equivalent(image, target, ec)) return "";
    ec.clear();
    fs::rename(image, target, ec);   // the running launcher keeps the file it has open
    if (ec) {
        const fs::path part = target.parent_path() / ("." + target.filename().string() + ".part");
        ec.clear();
        fs::copy_file(image, part, fs::copy_options::overwrite_existing, ec);
        if (!ec) fs::rename(part, target, ec);
        if (ec) {
            const std::string why = error_text(ec, target);
            fs::remove(part, ec);
            return why;
        }
        fs::remove(image, ec);   // a download folder the player can't write to keeps its copy
    }
    fs::permissions(target, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec | fs::perms::others_read |
                                fs::perms::others_exec, fs::perm_options::replace, ec);
    std::string error;
    if (!appimage::restart(target.string(), error))
        return "UCMR is installed in " + target.string() + ", but it couldn't be started: " + error;
    return "";
}

// What a new data folder holds after the first start at most (settings, the QML cache, logs): a bigger one has the
// player's own files and is never removed.
const uintmax_t NEW_DATA_MAX = 64u << 20;

// Whether the data folder can become a link to the tar.gz install `folder` (the one the offer named): "" yes, else
// why not. The first start has written its settings into the data folder by now, so other_install no longer applies.
std::string can_take_over(const fs::path &data, const fs::path &folder) {
    std::error_code ec;
    if (appimage::running().empty()) return "This launcher doesn't run from an AppImage.";
    if (!folder.is_absolute() || !fs::is_regular_file(folder / "UCMR_Launcher", ec) ||
        !fs::is_regular_file(folder / "launcher.json", ec))
        return "UCMR is no longer in " + folder.string() + ".";
    if (fs::is_symlink(data, ec) || !fs::is_directory(data, ec) || fs::equivalent(folder, data, ec))
        return "The data folder " + data.string() + " is not a new one.";
    uintmax_t size = 0;
    for (fs::recursive_directory_iterator it(data, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec)) size += it->file_size(ec);
    if (ec) return error_text(ec, data);
    if (size > NEW_DATA_MAX) return "The data folder " + data.string() + " holds files already, so it stays as it is.";
    return "";
}

// The data folder becomes a link to the tar.gz install `folder` (what the first start wrote into it goes), and the
// AppImage starts again once the launcher has closed: its start script then takes that folder as the data folder.
// The launcher must have stopped using the data folder first (core.cpp closes before). It starts again in any case,
// with the data folder as it was when the link can't be made. "" when done, else why not.
std::string takeover(const fs::path &data, const fs::path &folder) {
    std::string why = can_take_over(data, folder);
    if (!why.empty()) return why;
    const std::string image = appimage::running();
    const fs::path aside = data.parent_path() / ("." + data.filename().string() + ".first-start");
    std::error_code ec;
    fs::remove_all(aside, ec);
    fs::rename(data, aside, ec);
    if (ec) {
        why = error_text(ec, data);
    } else {
        fs::create_directory_symlink(folder, data, ec);
        if (ec) {
            why = error_text(ec, data);
            std::error_code back;
            fs::rename(aside, data, back);
        } else {
            fs::remove_all(aside, ec);   // links in it are removed, never followed
        }
    }
    std::string error;
    if (!appimage::restart(image, error)) why += (why.empty() ? "" : "\n") + ("The launcher couldn't be started again: " + error);
    return why;
}

}  // namespace

extern "C" {

// What the AppImage's first start asks (JSON): {"takeover": "<tar.gz install>", "install": "<~/Applications/...>",
// "replaces": true when a file is there already}; a key is left out when there is nothing to ask. {} outside an AppImage.
UN_API int un_appimage_offer(const char *data, const char *user_dir, char *out, int cap) {
    if (!data || !*data || !user_dir || !*user_dir) return give("{}", out, cap);
    return give(json::dump(offer(data, user_dir), false), out, cap);
}

// The answer to installing: yes moves the AppImage and starts it from there (install above); both are remembered.
// The text is "" when done, else why not.
UN_API int un_appimage_install(const char *user_dir, int yes, char *out, int cap) {
    if (!user_dir || !*user_dir) return give("no user folder", out, cap);
    if (!yes) {
        remember(user_dir, false);
        return give("", out, cap);
    }
    return give(install(user_dir), out, cap);
}

// Taking over the tar.gz install `folder`: now 0 only checks that it can be done (can_take_over), now 1 does it
// (takeover above, once the launcher stopped using the data folder). The text is "" when it can be or was done, else
// why not.
UN_API int un_appimage_takeover(const char *data, const char *folder, int now, char *out, int cap) {
    if (!data || !*data || !folder) return give("no data folder", out, cap);
    return give(now ? takeover(data, folder) : can_take_over(data, folder), out, cap);
}

}  // extern "C"

#endif
