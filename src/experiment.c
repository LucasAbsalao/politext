#include <stdio.h>

int main() {
  char c, C;

  c = 'q';
  C = 'Q';

  char c_u = c & 0xdf;
  char C_l = C | 0x20;

  printf("%c and %c\n", c_u, C_l);
}
