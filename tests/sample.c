#include <stdio.h>

int main() {
  int a;
  int b;
  int result;

  a = 15;
  b = 10;
  b = b * 2;

  // Check constant folding capability
  int x;
  x = 5 + 3;

  result = a + b - x;

  printf("%d\n", a);
  printf("%d\n", b);
  printf("Result is: %d\n", result);

  return 0;
}
