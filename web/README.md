# Account page: how it reaches RPCN servers

`docs/website/account.html` creates RPCN accounts on any RPCN server. A web page cannot open a plain TCP connection, so
the bytes go through a small relay:

```
browser: rpcn_client.cpp (WebAssembly) == TLS ==> relay.cpp (WebSocket to TCP) == the same TLS ==> RPCN server
```

- **`rpcn_client.cpp`** checks the fields, derives the password as RPCS3 does, and speaks TLS and RPCN's protocol. The
  website's deployment builds it (`.github/workflows/deploy.yml`).
- **`relay.cpp`** passes encrypted bytes on. It cannot read names, passwords or email addresses, and logs nothing about
  visitors. It serves this website only, reaches public IPv4 addresses and ports from 1024 up, passes TLS only, and
  limits each visitor to 12 connections in ten minutes, 45 seconds and 64 KB each way.
- As in RPCS3 and the launcher, the RPCN server's certificate is self-signed and not checked. Whoever runs the relay
  could therefore pose as the RPCN server: run it on a machine you trust.

## Running the relay

It needs a machine that is always on, and a domain name with a certificate, because browsers accept only encrypted
WebSockets on an `https` page. A small Linux server is enough.

1. Build it there: `bash web/build.sh relay` (needs clang). Copy `web/build/ucmr-relay` to `/usr/local/bin/`.
2. Start it with the system, `/etc/systemd/system/ucmr-relay.service`:

   ```ini
   [Service]
   ExecStart=/usr/local/bin/ucmr-relay --behind-proxy
   DynamicUser=yes
   Restart=always

   [Install]
   WantedBy=multi-user.target
   ```

   Then `systemctl enable --now ucmr-relay`.
3. Put a web server with a certificate in front. With [Caddy](https://caddyserver.com), the whole `Caddyfile` is:

   ```
   relay.example.com {
       reverse_proxy 127.0.0.1:8031
   }
   ```

   `https://relay.example.com` now answers "UCMR relay: running".
4. On GitHub, open Settings, Secrets and variables, Actions, Variables, and add `RPCN_RELAY` with the value
   `wss://relay.example.com`. Then run the workflow "Deploy to GitHub Pages". The address never goes into the
   repository. Without the variable, the page sends visitors to the launcher's own sign-up.

`--behind-proxy` takes the visitor's address from the web server's `X-Forwarded-For`; leave it out if there is none.

## Test

`bash web/build.sh test` (needs OpenSSL) goes the whole way with a small RPCN server of its own, and checks the relay's
limits. No real server is used. To try the page by hand, `web/build/account_test --serve 18042` runs that server, and
`ucmr-relay --allow-private --origin http://localhost:<port>` lets a local copy of the page reach it.
