# Step 4: Start the server

The **server** is a program that receives the readings and keeps them. The project includes a small test server that runs on your own computer. It shows a **dashboard**, a web page with the latest readings.

> The test server is a tool for trying things out. It has no user accounts, anyone who can reach its port can see the dashboard, and its standard key is public. Do not put it on the internet.

## What you need

- A computer on the same Wi-Fi network as the screen.
- The project files from [step 3](s3-load-software.md). With way B, download them now: [project files](https://github.com/dviviantoro/rec-device-lite/archive/refs/heads/main.zip).
- **Node.js** version 20 or newer, a free program that runs the server.

## Do this

### Install Node.js

1. Download it from [nodejs.org](https://nodejs.org/) and install it.
2. Open a terminal and type:

```bash
node --version
```

The answer must start with `v20` or a higher number.

### Start the server

In a terminal, inside the project folder, type:

```bash
cd server
npm start
```

It prints something like this:

```output
REC test server on http://localhost:8787   (dashboard: /, web app: /app/)
Device keys accepted: demo-key (default, set REC_KEYS to change)
  server URL for the device: http://192.168.1.20:8787/v1
```

1. Write down the address in the last line. Yours has different numbers.
2. Write down the **device key**, `demo-key`. It is the password the screen uses with the server.
3. If the computer asks whether to allow connections, allow them. A **firewall** that blocks port 8787 stops the screen from reaching the server.
4. Leave this terminal open. Closing it stops the server.

`localhost` means "this computer". The screen needs the other address, the one with numbers.

### Try the server without the screen

Open a second terminal in the project folder and type:

```bash
cd server
npm run sample
```

It pretends to be a device and sends a reading every 5 seconds:

```output
hello ok, server time 1797216743
reading 0: HTTP 200  P=1222 W
reading 1: HTTP 200  P=1275 W
```

Press Ctrl+C to stop it.

### Settings you can change

| Setting | Standard value | Meaning |
|---|---|---|
| `PORT` | `8787` | the port the server listens on |
| `REC_KEYS` | `demo-key` | accepted device keys, separated by commas, so each device can have its own |
| `DATA_DIR` | `server/data` | the folder for `readings.ndjson`, where readings are saved |
| `HTTPS=1` | off | serve HTTPS with a certificate you made yourself. For the pairing page only |

Readings are also saved in `server/data/readings.ndjson` and loaded again at the next start.

You can also write your own server. See [the server interface](ref-server-api.md).

## You should see

- The dashboard at <http://localhost:8787/> on the computer.
- After `npm run sample`, a card for `REC-TEST` with voltage, current, power and a small graph.

## If you don't

| Problem | What to do |
|---|---|
| `node` is not found | Close the terminal and open a new one. If it still fails, install Node.js again |
| The port is already in use | Another program uses 8787. Set `PORT` to another number and use that number in the address |
| There is no line with "server URL for the device" | The computer is not on a network. Connect it to Wi-Fi and start the server again |
| The dashboard is empty | No device has sent anything yet. That is normal before step 5 |

## Next

[Step 5: Pair with your phone](s5-pair.md).
