# K3030

A focus timer for the Kobo Clara Colour.

![K3030 running in a simulator](flight.gif)

Choose 10, 15, 25 or 45 minutes with the dial at the bottom, then press the red button. A short break follows. Hold the red button for 2 seconds to cancel.

The GIF is sped up.

To try it in a browser, without a Kobo, you need Node.js:

```bash
cd app
npm ci
npm start
```

Then open the address it prints.

## Install

It was only tried on a Kobo Clara Colour. Other models may need changes. It runs as root and closes Kobo's own app while it is open, so install it at your own risk. The Kobo does not sleep while it runs, and battery life has not been measured.

If you use a coding agent, point it to [`skills/install-k3030/SKILL.md`](skills/install-k3030/SKILL.md).

To do it yourself, you need Docker and `uuencode` (on Linux it is in `sharutils`).

1. Connect the Kobo over USB, rename `.kobo/ssh-disabled` to `.kobo/ssh-enabled` and restart it.
2. Connect it to Wi-Fi and run `ssh root@<address>`. The first login asks for a new password.
3. Build the app and copy it over:

```bash
kobo/build.sh
kobo/install.sh <address>
```

Hold the Kobo sideways with the logo on the right.

The power button closes the app and restarts the Kobo. It also restarts by itself after 4 hours. To open the app again:

```bash
echo /opt/gea-k3030/start.sh | ssh root@<address>
```

To remove it, close it first and then run:

```bash
echo 'rm -r /opt/gea-k3030' | ssh root@<address>
```

Rename the SSH file back when you are done.

## Credits

Built with [GeaStack](https://geastack.com).

[FBInk](https://github.com/NiLuJe/FBInk) and [KOReader](https://github.com/koreader/koreader) were the references for the Kobo screen and touch. The fonts are Fraunces and Nunito, under the [Open Font License](app/assets/fonts).

MIT licensed.
