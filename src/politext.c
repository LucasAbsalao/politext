/*** Includes ***/
#include <asm-generic/errno-base.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

/*** Macros ***/
#define CTRL_KEY(k) ((k) & 0x1f)

/*** Data ***/
struct termios orig_termios_config;

/*** Terminal ***/
void die(const char *s) {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

void disableRawMode() {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios_config) == -1)
    die("disableRawMode - tcsetattr");
}

void enableRawMode() {

  if (tcgetattr(STDIN_FILENO, &orig_termios_config) == -1)
    die("enableRawMode - Get terminal attributes before enabling raw mode "
        "using tcgetattr");
  atexit(disableRawMode);

  struct termios raw = orig_termios_config;

  raw.c_iflag &= ~(IXON | ICRNL | BRKINT | INPCK |
                   ISTRIP); // Turn off software flow control bytes (ctrl+s and
                            // ctrl+q) and carriage return new line (CRNL)
  // The other BRKINT (break condition causes causa a SIGINT signal to interrupt
  // the program, such as ctrl+c), INPCK (Parity Checking) and ISTRIP (strip
  // last bit - transform it into 0-) are probably already turned off even in
  // canonical mode

  raw.c_cflag |= (CS8); // Character size to 8 bits (probably already setted)

  raw.c_oflag &= ~(OPOST);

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

/*** Output ***/
void editorRefreshScreen() {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);
}

/*** input ***/
void editorProcessKeypress() {
  char key_pressed = editorReadKey();

  switch (key_pressed) {
  case CTRL_KEY('q'):
    editorRefreshScreen();
    exit(0);
    break;
  }
}

/*** Init ***/
int main() {

  enableRawMode();

  while (1) {
    editorRefreshScreen();
    editorProcessKeypress();
  }

  return 0;
}
