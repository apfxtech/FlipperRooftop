<p align="center">
  <img src=".catalog/screenshots/1.png" width="70%"/>
</p>

A small arcade rescue game for the Flipper Zero. People keep appearing on the
roofs of four buildings, and every one of them sets the building under their feet
on fire. You fly the rescue helicopter: hover over a roof, lower the rope, let
someone grab it, pull them up and carry them to the safe building on the right.
Leave a roof crowded for too long and the building burns, shakes and collapses,
and the game is over.

This is a port, not an original game. **Rooftop Rescue** was written by
**Bert van't Veer** for the [Arduboy](https://www.arduboy.com) in 2019. This
repository carries it over to the Flipper Zero: the Arduboy libraries are gone,
and the game now talks to the Flipper API directly, drawing into the firmware's
canvas buffer, playing its sound effects on the speaker and keeping its best score
on the SD card.

## The rescue

The helicopter stops at five points: over each of the four rooftops and over the
safe building on the right. It only flies with the rope up, and the rope only
goes down while the helicopter hovers still over a rooftop. Survivors pace back
and forth on their roof, and one grabs the rope when they pass right under the
hook; pulling the rope back up brings them aboard.

The helicopter holds three people. With three aboard the rope stays up and an
alarm sounds, and it is time to fly to the safe building, where the passengers
climb out one at a time. Every person delivered is one point.

## Fire

A building catches fire the moment the first survivor appears on its roof, and
from then on the clock runs:

| Time | |
|---|---|
| 8 s | first flames |
| 12 s | second flames |
| 15 s | third flames |
| 22 s | the building starts shaking |
| 30 s | the building collapses and the game is over |

Only getting every survivor off that roof stops the clock, and the fire dies down
one to three seconds later. No new survivor appears on a building that is already
shaking, and one on a collapsing building can no longer grab the rope. A roof holds
two survivors at most, three in the late stages.

## Stages

The game runs in stages. Each stage sets how many people must be rescued to move
on, and the same number caps how many can be waiting on the roofs or riding in
the helicopter at once. While there is room under the cap, a new survivor appears
every three to five seconds.

| Stage | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| People | 1 | 2 | 3 | 3 | 4 | 6 | 3 | 3 | 5 | 7 | 1 | 4 |

| Stage | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| People | 5 | 5 | 6 | 6 | 3 | 5 | 7 | 8 | 9 | 10 | 11 | 12 |

Stage 24 is reached after 117 rescues and lasts for the rest of the game.

## UFO

Two minutes into a game a UFO drifts across the sky from left to right on a wave,
and from then on another one comes 40 seconds after the last one has gone. If it
touches the helicopter, the helicopter explodes and the game is over. A new
survivor waits a second while a UFO arrives.

## Controls

| Key | Action |
|---|---|
| Left / Right | fly to the next building, with the rope up |
| Down | lower the rope |
| Up | pull the rope up |
| OK | lower the rope, or pull it up when it is down |
| Back | open or close the menu; the game waits while it is open |
| Back held | exit the game |

On the title screen **OK** starts a game and **Back** opens the menu. In the menu
**Up** and **Down** choose between Sound, Start game (End game during a game),
Reset and Credits, and **OK** confirms. Reset clears the best score and sets the
sound back to its default. The best score is shown on the title screen.

## How it works

The game logic is the original Rooftop Rescue, kept close to the Arduboy code: the
helicopter, the rope, the survivors, the buildings and the UFO are small structs
updated once a frame, with every duration counted in frames. The helicopter
accelerates towards its next stop and brakes in the last 16 pixels, the rope pays
out half a pixel per frame, and the survivors pace along their roofs on a cosine.

The port replaces everything under that logic. The game draws into its own 1 KB
framebuffer through 1bpp primitives, sprites with separate masks and its own
5x7 font, and the draw callback copies it straight into the firmware's canvas
buffer. Input arrives as Flipper key events through a message queue and is folded
into the button bitmask the game expects, with OK as the Arduboy's A button and
Back as its B button: a short press of Back is B, and so is Back pressed together
with another key, while Back held alone for 0.8 seconds leaves the app. The frame
loop runs at 60 frames per second, and the game's tone sequences play on the
speaker from the same loop. Sound starts off when the Flipper is in stealth mode.
The best score is kept in two bytes at `/ext/apps_data/rooftop/eeprom.bin`,
written when a game ends on a new record and after a reset.

## Building

The easiest way is [qUnleashed Desktop](https://github.com/DarkFlippers/qUnleashed)
and its Flibler tool (Tools > Flibler): point it at this repository, either the
Git URL or a local folder, pick the firmware channel, and it builds the `.fap`
on your computer when the SDK and toolchain are ready, or on the build server
otherwise, and can install it straight onto the connected Flipper.

The manual way is the firmware's build tool. Put the repository in
`applications_user/` of an Unleashed (or compatible) firmware tree and run:

```
./fbt fap_rooftop
```

## License

Rooftop Rescue is released under the [MIT License](LICENSE), copyright (c) 2019
Bert van't Veer. The Flipper Zero port's files are released under the MIT License
as well.

## Credits

**Rooftop Rescue** is the work of **Bert van't Veer** (2019) -
[BertVeer/Rooftop](https://github.com/BertVeer/Rooftop), with an extra rope
control and a sound toggle fix by Mr.Blinky and memory savings by Pharap.

The Flipper Zero port is by ApertureFox Technology.

## Donation

| Service | Remark | QR Code | Link |
|---|---|---|---|
| <img src="https://cdn.simpleicons.org/boosty" alt="Boosty" width="14"/> **Boosty** | Support the project | <div align="center"><a href="https://boosty.to/apfxtech/donate"><img src="https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https%3A%2F%2Fboosty.to%2Fapfxtech%2Fdonate" alt="Boosty donation QR code" width="140"/></a></div> | [boosty.to/apfxtech/donate](https://boosty.to/apfxtech/donate) |
| <img src="https://raw.githubusercontent.com/gist/PonomareVlad/55c8708f11702b4df629ae61129a9895/raw/1657350724dab66f2ad68ea034c480a2df2a1dfd/YooMoney.svg" alt="YooMoney" width="14"/> **YooMoney** | RU payments only | <div align="center"><a href="https://yoomoney.ru/fundraise/1IV33POM6H4.260711"><img src="https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https%3A%2F%2Fyoomoney.ru%2Ffundraise%2F1IV33POM6H4.260711" alt="YooMoney donation QR code" width="140"/></a></div> | [yoomoney.ru/fundraise/1IV33POM6H4.260711](https://yoomoney.ru/fundraise/1IV33POM6H4.260711) |
