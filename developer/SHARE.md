# How files get to the board

For anyone who wants to write another program that sends files, for example for a phone. The board's side is `main/share/share.c`, this app's side is `share.js`. Both use port **45210** and only the local network.

The board listens only while its **Share** app is open.

## Finding a board

Send the text `HANDS?1` as a UDP broadcast. Every board that is ready answers the sender:

`HANDS!1` tab name tab port tab version of hands OS tab `ready` or `busy`

## Sending

Open a TCP connection. All lines end with a newline, and their parts are separated by tabs.

1. The PC sends its list and an empty line. Up to 200 files, each smaller than 4 GB.

```
HANDS1
from	Name of the PC
file	5120000	Song.mp3
file	204800	Photo.jpg

```

2. The board answers `ask`, and a person decides on its screen. That can take two minutes. Close the connection to take the question back.
3. The board answers `yes` tab `card` or `board`, or `no` tab and why: `declined`, `nobody`, `busy`, `closed`, `many`, `big` or `bad`.
4. After `yes`, the PC sends the files in the same order without anything between them: all bytes of a file, then its CRC-32 as four bytes, the lowest first.
5. Meanwhile the board sends `got` tab bytes written so far, and for every file `ok` or `bad` tab its number, starting at 0. `bad` means it arrived damaged and wasn't kept.
6. At the end the board sends `done`. If it has to end earlier it sends `stop`.

The board makes names safe, never replaces a file ("Song (2).mp3"), and writes only into the folder `Received`. Files travel without encryption, so use a Wi-Fi that you trust.
