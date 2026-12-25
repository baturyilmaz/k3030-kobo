---
name: install-k3030
description: Build K3030, a focus timer, and install it on a Kobo Clara Colour over SSH. Use when the user wants to install, start, close or remove K3030 on their Kobo.
---

# Install K3030

K3030 is a focus timer for the Kobo Clara Colour. It takes the place of Kobo's own app while it is open. Closing it restarts the Kobo, and Kobo's own app comes back.

## Before you start

- Ask which Kobo the user has. K3030 was only tried on a Clara Colour. On another model, say that it may not work and ask before going on.
- Tell the user that it runs as root, at their own risk, and get a yes before you install.
- Never ask for the Kobo's password. If SSH needs one, let the user run the command in their own terminal.
- Only change `/opt/gea-k3030` and the K3030 files in `/tmp` on the Kobo.

## Steps

1. Check that Docker is running and `uuencode` is installed.
2. Ask the user to follow steps 1 and 2 of Install in `README.md`, which turn on SSH, and to give you the Kobo's address.
3. Run `kobo/build.sh`. The first build downloads about 2 GB.
4. Run `kobo/install.sh <address>`. It copies the app and starts it.
5. Ask the user if the timer is on the screen. If not, read the log with `echo 'cat /tmp/gea-app.log' | ssh root@<address>`. After a restart the log is in `/opt/gea-k3030/last-run.log`.

The commands to open it again and to remove it are in `README.md`. When the user is done, remind them to turn SSH off.
