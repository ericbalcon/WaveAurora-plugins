#!/bin/sh
# Installer script. Old manual copies in the user's Library shadow the installed version: remove those of WaveAurora only.
U=$(stat -f%Su /dev/console 2>/dev/null)
if [ -n "$U" ] && [ "$U" != "root" ]; then
  H=$(dscl . -read /Users/"$U" NFSHomeDirectory 2>/dev/null | awk '{print $2}')
  if [ -n "$H" ]; then
    rm -rf "$H/Library/Audio/Plug-Ins/Components/WaveAurora.component" "$H/Library/Audio/Plug-Ins/VST3/WaveAurora.vst3"
  fi
  # the AU caches are kept: deleting them makes Logic rescan every plug-in of the user
fi
killall -9 AudioComponentRegistrar 2>/dev/null
exit 0
