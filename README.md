# Multi client chat server

![running locally](./assets/local_run.png)

building:

```bash
git clone github.com/srj-17/multi-client-chat-server
cd multi-client-chat-server
make
```

running:

1. running the server

```bash
./build/server
```

2. connecting the client(s) to the server

```bash
./build/client localhost

# or if your server is on a different host
./build/server 192.x.x.x

# or
./build/server hostname
```

3. talk!

> [!NOTE]
> Make sure that your port `3490` is open, and reachable (not blocked by
> firewalls)
