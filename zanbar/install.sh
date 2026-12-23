#!/bin/sh
# Install ZanBar into the current user's Xfce session.
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
echo "Backing up the current panel (if present)..."
if [ -f "$HOME/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml" ]; then
  cp "$HOME/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml" \
     "$HOME/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml.bak"
fi
mkdir -p "$HOME/.config/xfce4/xfconf/xfce-perchannel-xml" "$HOME/.local/share/applications" "$HOME/.config/autostart"
cp "$DIR/files/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml" \
   "$HOME/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml"
cp "$DIR/files/.local/share/applications/zanos-drawer.desktop" \
   "$HOME/.local/share/applications/zanos-drawer.desktop"
cp "$DIR/files/etc/xdg/autostart/zanos-appmenu.desktop" \
   "$HOME/.config/autostart/zanos-appmenu.desktop"
if [ -w /usr/local/bin ]; then
  cp "$DIR/files/usr/local/bin/zanos-drawer" /usr/local/bin/zanos-drawer
  cp "$DIR/files/usr/local/bin/zanos-appmenu-setup" /usr/local/bin/zanos-appmenu-setup
  chmod +x /usr/local/bin/zanos-drawer /usr/local/bin/zanos-appmenu-setup
else
  echo "No write access to /usr/local/bin. Run with sudo or copy the two"
  echo "files from usr/local/bin by hand."
fi
if ! grep -q 'GTK_MODULES="appmenu-gtk-module"' "$HOME/.profile" 2>/dev/null; then
  printf '\nexport GTK_MODULES="appmenu-gtk-module"\n' >> "$HOME/.profile"
fi
echo "Done. Log out and back in to use ZanBar."
