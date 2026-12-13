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

/*

%rsp = %rbp
%edi = $1
%eax = $1

add_one_if_even
------------------
return address
-
rbp value
- %rbp^
$1        // result variable?
-
4b empty
-
4b empty
-
4b empty
-
$1
-
4b empty
- %rsp^

------------------


%rbp
is_even
------------------
return address
-

------------------

*/
