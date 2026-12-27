ZanBar - the ZanOS top bar for Xfce

ZanBar is the top panel from ZanOS, packaged on its own for people who
enjoy it. It gives an Xfce desktop a macOS-style top bar: the ZanOS menu
button, an App Drawer button, the focused program's menus (File, Edit,
View and so on), the open windows, the system tray and the clock. It also
includes the ZanOS App Drawer, a full-screen grid of every installed
program with search.

What is in this package

  .config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml
      The panel layout, size, look and plugin order.
  .config/gtk-3.0/gtk.css
      Panel colors only: a dark bar with light text, borders and hover
      marks. The bar stays readable with a dark theme, a light theme or
      automatic colors. Other programs keep your theme.
  usr/local/bin/zanos-drawer
      The App Drawer program (Python 3, GTK 3).
  .local/share/applications/zanos-drawer.desktop
      The App Drawer menu entry.
  usr/local/bin/zanos-appmenu-setup
      Sets the Xfce settings that make the global menu work.
  etc/xdg/autostart/zanos-appmenu.desktop
      Starts zanos-appmenu-setup with the session.
  etc/environment
      Sets GTK_MODULES for the global menu.

Needs (Debian/Ubuntu)

  xfce4, xfce4-panel, xfce4-whiskermenu-plugin, xfce4-appmenu-plugin,
  appmenu-gtk3-module, appmenu-registrar, libdbusmenu-glib4,
  libdbusmenu-gtk3-4, python3, python3-gi, gir1.2-gtk-3.0

Install

  1. Install the packages above.
  2. Back up your current panel:
       cp ~/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml \
          ~/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml.bak
  3. Copy the files from this package into your home and system:
       cp -r .config ~/
       cp -r .local ~/
       sudo cp usr/local/bin/zanos-drawer /usr/local/bin/
       sudo cp usr/local/bin/zanos-appmenu-setup /usr/local/bin/
       sudo chmod +x /usr/local/bin/zanos-drawer /usr/local/bin/zanos-appmenu-setup
       cp etc/xdg/autostart/zanos-appmenu.desktop ~/.config/autostart/
  4. Add this line to ~/.profile (or /etc/environment):
       GTK_MODULES="appmenu-gtk-module"
  5. Log out and back in. The panel reads the new layout at login.

Notes

  - The panel file replaces your existing Xfce panel layout. Keep the backup.
  - Qt programs keep their in-window menus; Debian 13 does not ship
    appmenu-qt5.
  - The App Drawer lists every .desktop program with a command line. Settings
    dialogs are left out.
  - This is the ZanOS top bar. It is not a full desktop; you still need an
    Xfce session, a dock (Plank is used on ZanOS) and your own wallpaper.
  - The colors come from ~/.config/gtk-3.0/gtk.css. The rules apply to the
    panel only (the .xfce4-panel widget), so other GTK programs keep the
    theme you pick. If you had your own gtk.css, install.sh keeps it as
    gtk.css.before-zanbar.
