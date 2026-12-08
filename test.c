#include <stdbool.h>

bool is_even(int num)
{
  bool result = num % 2 == 0;
  return result;
}

int add_one_if_even(int a) {
  int result = a;

  if(is_even(a))
  {
    result = a + 1;
  }

  return result;
}

int main(void) {
  int abc = add_one_if_even(1);
  abc = add_one_if_even(abc);
}
