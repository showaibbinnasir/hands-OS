# The cable between the PC and the board

115200 baud over the USB cable that is also used for flashing and for the log. One message per line:

    @HX1 <number> <command> <fields> *<crc32>

Fields are separated by spaces and percent-encoded (also `%`, `@` and `*`). The CRC-32 covers everything between `@` and ` *`. Lines that don't fit are ignored; the PC repeats a line until the board confirms its number. Meaning never depends on a line arriving only once.

| From the PC | Meaning |
| --- | --- |
| `H pc queued` | I'm here, sent every 1.5 s. After 7 s of silence the board forgets everything |
| `Z` | Forget all agents and requests |
| `S id agent project state line seconds` | An agent: 0 working, 1 needs you, 2 finished |
| `X id` | This agent is gone |
| `R id agent project title why risk seconds flags length crc` | A request. risk: 0 only looks, 1 changes things, 2 careful. flags: `c` cut short, `d` a file change |
| `B id offset text` | A piece of its text |
| `C id how` | It is over: 0 approved, 1 refused, 2 on the PC, 3 no answer, 4 stopped asking |

| From the board | Meaning |
| --- | --- |
| `k boot` | Got it, with the number of the line. `boot` changes when the board restarts |
| `a id y\|n\|p` | The answer, repeated until `C` arrives: yes, no, or on the PC |

## Rules
- Only a `y` for the request that is open right now, whose text arrived completely, is a yes. Silence, a pulled cable, a restart or an error is no answer, and the agent then asks on the PC.
- The board can't say yes to text that was cut short, nor before the end of it was on the screen. Risky requests need a long press.
- Characters the board can't draw are spelled out as `\u{...}`, so nothing can hide.
- The helper listens on 127.0.0.1 only and needs a secret that is made on this PC.
