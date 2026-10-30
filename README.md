# Installation guide

## GUI Checks

### FIRST Verifications

Check if Make and gcc are installed.
Type the following commands in your terminal: 

```bash
gcc --version
make --version
```

### Install GTK-3.0

You must install GTK and its dependencies to run.
Type the following command in your terminal.

```bash
sudo apt install libgtk-3-dev
```

Then, check the installation with :

```bash
pkg-config --modversion gtk+-3.0
```

If you are experiencing issues while installing, refer to the GTK website : https://docs.gtk.org/gtk3/

# Process of the application

First, you will want to compile and execute the project through the makefile.
Type the following commands in your terminal 

```bash
make
./ocr_gui
```

Users will be met with the user interface.
Users may insert an image on clicking on the "load" button in the file dropdown menu.
A loaded image gives access to all the following actions:
Preprocessing, File actions, rotation.
Preprocessing is found in the "Solve" dropdown menu. At this time, OCR and the solver program are not implemented due to a lack of character reocgnition.
At this time, preprocessing grayscales the image and finds a grid in which there are letters. Each letter is saved in png format in an "output" directory.
Images can be manually rotated.
If users wish to save the image, click on the "Save" button at the bottom of the window or in the file dropdown menu.
To revert all changes, select "reset" in the the file dropdown menu.

Users can close the window by pressing the escape key or by clicking the red cross.

# Testing

## Preprocessing

Grayscale can be tested by loading any image with color and calling the preprocessing action on it. The image will be turned to black and white. If it contains any word search grids, the letters will be saved in an "output" directory.

## Solver program

A solver.c file that is linked to gui exists at the root, but cannot be used yet due to a lack of character recognition. To test the solver program, users must enter the solver\_proof directory. There, solver\_proof can be compiled and executed using the following commands : 

```bash
gcc -Wall -Wextra solver.c -o solver
./solver <file> <word>
```

## Proof of concept of neural network : XNOR

To test the proof of concept of the neural network, users must enter the neuralnetwork/poc/ directory.
There exists a file : POC.md with explanations on the full compilation and execution.
