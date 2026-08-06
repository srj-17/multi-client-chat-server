#include <stdint.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
  int a[] = {1, 2, 3};
  for (int i = 0; i < 3; i++) {
    printf("%d", *(int *)((char *)a + i * sizeof(a[0])));
  }
}
