#include <stdio.h>

int main() {
  int x;
  int y;
  int z;
  y = 10;
  z = 20;

  x = y + z;
  x = y + z;

  printf("%d", x);
  y = z * 5;
  y = z * 5;
  printf("%d", y);
  z = x - y;
  printf("%d", z);
  return 0;
}