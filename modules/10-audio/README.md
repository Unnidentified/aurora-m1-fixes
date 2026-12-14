# 10 Audio [Shared — GNOME & Budgie]

Speaker protection and the MacBook Pro speakers as default output.

## Install

Aurora ships the speaker protection stack but it needs the tuning for this exact machine once:

```sh
sudo aurora-speaker-upgrade
```

This downloads the pinned Apple tuning firmware, compiles the AID8 tuning for this Mac, switches the kernel to Speaker Protection, and enables `speakerguardd-v2`. It needs network. Nothing goes in the backup zip for this module except this note, because the tuning is rebuilt per machine by the command itself.

## Depends on

- Module 00 only (Aurora base system).

## Turn off

Not recommended: unprotected speakers can be damaged by loud output. The Aurora tools own this area; do not replace with pipewire experiments.

## Check

- `pactl info` shows default sink `sgv2.voicing.j314`.
- Play audio: sound comes from the internal speakers, no crackle at low volume.
