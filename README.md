# Installation guide

## GUI Checks

### FIRST Verifications

Check if Make and gcc are installed.
Type the following commands in your terminal: 

```
gcc --version
make --version
```

### Install GTK-3.0

You must install GTK and its dependencies to run.
Type the following command in your terminal.

```
sudo apt install libgtk-3-dev
```

Then, check the installation with :

```
pkg-config --modversion gtk+-3.0
```

If you are experiencing issues while installing, refer to the GTK website : https://docs.gtk.org/gtk3/
