# Rooftop Rescue

A small arcade rescue game on the 128x64 one-bit screen. People keep appearing on the roofs of four buildings, and every one of them sets the building under their feet on fire. You fly the rescue helicopter: hover over a roof, lower the rope, let someone grab it, pull them up and carry them to the safe building on the right. Leave a roof crowded for too long and the building burns, shakes and collapses, and the game is over.

Rooftop Rescue is a Flipper Zero port of the Arduboy game by Bert van't Veer (2019). The port by ApertureFox Technology is native Flipper code: the original game logic on its own one-bit framebuffer, drawn onto the Flipper canvas at 60 frames per second, sound effects on the speaker, and the best score kept on the SD card.

## The rescue

- **Flying** - the helicopter stops over each of the four rooftops and over the safe building on the right. It only flies with the rope up.
- **The rope** - goes down only while the helicopter hovers still over one of the four rooftops. A survivor pacing the roof grabs it when they pass right under the hook, and pulling the rope back up brings them aboard.
- **Room aboard** - the helicopter holds three people. With three aboard the rope stays up and an alarm sounds.
- **Drop-off** - over the safe building the passengers climb out one at a time, and each one is worth a point.

## Fire

From the moment the first survivor appears on a roof, the flames on that building grow at 8, 12 and 15 seconds, the building starts shaking at 22 seconds and collapses at 30, and a collapse ends the game. Only getting every survivor off that roof stops the clock, and the fire dies down a moment later. A roof holds two survivors at most, three in the late stages.

## Stages

The game runs in stages. Each stage sets how many people must be rescued to move on, and the same number caps how many can be waiting on the roofs or riding in the helicopter at once. It starts at one, climbs with a few breathers in between, and reaches twelve after 117 rescues, where it stays for good. While there is room under the cap, a new survivor appears every three to five seconds.

## UFO

Two minutes into a game a UFO drifts across the sky from left to right on a wave, and from then on another one comes 40 seconds after the last one has gone. If it touches the helicopter, the helicopter explodes and the game is over.

## Score

Every person delivered to the safe building is one point. The best score is shown on the title screen and saved to the SD card.

## Controls

- **Left / Right** - fly to the next building, with the rope up
- **Down** - lower the rope
- **Up** - pull the rope up
- **OK** - lower the rope, or pull it up when it is down
- **Back** - open or close the menu; the game waits while it is open
- **Back held** - exit the game

On the title screen **OK** starts a game and **Back** opens the menu. In the menu **Up** and **Down** choose between Sound, Start game (End game during a game), Reset and Credits, and **OK** confirms. Reset clears the best score. Sound starts switched off when the Flipper is in stealth mode.

## Credits

Original Arduboy game by **Bert van't Veer** (2019) - [BertVeer/Rooftop](https://github.com/BertVeer/Rooftop), released under the MIT license. Flipper Zero port by **ApertureFox Technology**.
