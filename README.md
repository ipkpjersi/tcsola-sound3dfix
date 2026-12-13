# Sound3DFix

Makes True Crime: Streets of LA's positional sounds (gunshots, fights, most effects) audible
under Wine and Proton.

## The problem

The game gives every 3D sound a minimum distance of 0, which its own code raises to about
7e-37, and a maximum distance of 46.875, 93.75 or 187.5. Wine's DirectSound lowers a 3D
sound's volume by `20 * log10(distance / minimum distance)` dB, so with that minimum every
sound not exactly at the listener gets a volume of minus infinity: silence.

`WINEDEBUG=+dsound3d` shows it directly:

    dist. att: Distance = 4.000000, MinDistance = 0.000000 => adjusting volume 0 to -inf

Music, voices and menu sounds are not 3D, so they still play, which makes the missing
gunshots and fight sounds easy to mistake for a missing-file problem.

## The fix

An ASI plugin. The game sets a sound's two distances in one function (`TrueCrime.exe`
`0x661d40`: handle, minimum, maximum), called from one place (`0x5f272b`). The plugin points
that call at its own function, which raises the minimum distance to `MinDistancePercent` of
the maximum and then calls the game's.

It checks the game's code first and patches nothing if it differs. No DLL override is
needed. With `PROTON_LOG=1`, the Proton log shows `Sound3DFix: patched` as a
`warn:debugstr` line.

## Installing

Needs an ASI loader. The Fusion Fix ships one (`d3d8.dll`) and loads plugins from
`scripts/`.

    cp Sound3DFix.asi Sound3DFix.ini  <game>/scripts/

To remove it, delete the two files.

## Configuring

`Sound3DFix.ini` sits beside the plugin and is read when the game starts.

| Key | Default | Meaning |
|---|---|---|
| `MinDistancePercent` | 10 | a sound plays at full volume up to this share of its maximum distance (1 to 100) |

Beyond that distance a sound fades by 6 dB each time the distance doubles: with 10, it is
20 dB down at the maximum distance and no quieter past it. Higher is louder at a distance.
100 means no fading by distance at all; when tried, that made everything else too loud.

The gunshots stay quieter than the other effects whatever the setting: the recordings
themselves are quiet. Raising their level is a separate change to the game's WAV files.

## Building

Needs MinGW-w64 for 32-bit Windows (`gcc-mingw-w64-i686` on Debian and Ubuntu).

    ./build.sh               # builds Sound3DFix.asi; installs it too if this folder sits in the game folder
    ./build.sh /path/to/game # builds and installs into that game's scripts/

Installing copies `Sound3DFix.ini` only if there is none there yet, so your setting is kept.

## Scope

The PC version of True Crime: Streets of LA (`TrueCrime.exe`, image base `0x400000`) under
Proton, with the Fusion Fix. The defect only shows up under Wine, whose DirectSound follows
the minimum distance literally.
