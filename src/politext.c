/*** Includes ***/
#include <asm-generic/errno-base.h>
#include <asm-generic/ioctls.h>
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

/*** Macros ***/
#define CTRL_KEY(k) ((k) & 0x1f)

/*** Data ***/

typedef struct editorConfig {
  int screenRows;
  int screenCols;
  struct termios orig_termios;
} EditorConfig;

EditorConfig ec;

/*** Terminal ***/
void die(const char *s) {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

void disableRawMode() {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &ec.orig_termios) == -1)
    die("disableRawMode - tcsetattr");
}

void enableRawMode() {

  if (tcgetattr(STDIN_FILENO, &ec.orig_termios) == -1)
    die("enableRawMode - Get terminal attributes before enabling raw mode "
        "using tcgetattr");
  atexit(disableRawMode);

  struct termios raw = ec.orig_termios;

  raw.c_iflag &= ~(IXON | ICRNL | BRKINT | INPCK |
                   ISTRIP); // Turn off software flow control bytes (ctrl+s and
                            // ctrl+q) and carriage return new line (CRNL)
  // The other BRKINT (break condition causes causa a SIGINT signal to interrupt
  // the program, such as ctrl+c), INPCK (Parity Checking) and ISTRIP (strip
  // last bit - transform it into 0-) are probably already turned off even in
  // canonical mode

  raw.c_cflag |= (CS8); // Character size to 8 bits (probably already setted)

  raw.c_oflag &=
      ~(OPOST); // Turn off output post processing (\n turns into \r\n)

  raw.c_lflag &=
      ~(ECHO | ICANON | ISIG |
        IEXTEN); // Turn off echo mode, canonical mode, SIG signals (ctrl+c or
                 // ctrl+z) and ctrl+v for extending other control characters.

  // minimum number of bytes that read() needs before returning
  raw.c_cc[VMIN] = 0;

  // maximum amount of time before read() returns a value
  raw.c_cc[VTIME] = 1;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    die("enableRawMode - Enables raw mode using tcsetattr");
}

char editorReadKey() {
  ssize_t bytes_read;
  char key_pressed = 0;

  while ((bytes_read = read(STDIN_FILENO, &key_pressed, 1)) != 1) {
    if (bytes_read == -1 && errno != EAGAIN) {
      die("read");
    }
  }

  return key_pressed;
}

int getWindowSize(int *rows, int *cols) {
  struct winsize ws;

  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || cols == 0) {
    return -1;
  } else {
    *cols = ws.ws_col;
    *rows = ws.ws_row;
    return 0;
  }
}

/*** Output ***/
void editorEraseAndMoveCursor() {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);
}

void editorDrawRows() {
  int i;
  for (i = 0; i < ec.screenRows; i++) {
    write(STDOUT_FILENO, "~\r\n", 3);
  }
}

void editorRefreshScreen() {
  editorEraseAndMoveCursor();

  editorDrawRows();

  write(STDOUT_FILENO, "\x1b]H", 3);
}

/*** input ***/
void editorProcessKeypress() {
  char key_pressed = editorReadKey();

  switch (key_pressed) {
  case CTRL_KEY('q'):
    editorEraseAndMoveCursor();
    exit(0);
    break;
  }
}

/*** Init ***/
void initEditor() {
  if (getWindowSize(&ec.screenRows, &ec.screenCols) == -1) {
    die("initEditor - get window size");
  }
}

int main() {
  enableRawMode();
  initEditor();

  while (1) {
    editorRefreshScreen();
    editorProcessKeypress();
  }

  return 0;
}
