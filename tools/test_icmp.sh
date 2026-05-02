#!/bin/bash
for cond in eq ne sgt sge sle ugt ult uge ule; do
  cat > /tmp/test_icmp_${cond}.ir << EOFIR
define i32 @main()
{
	declare i32 %l0
	declare i32 %l1
	declare i32 %l2
	declare i1 %t3
	entry
	%l1 = 10
	%l2 = 20
	%t3 = icmp ${cond} %l1,%l2
	%l0 = %t3
	br label .L4
.L4:
	exit %l0
}
EOFIR
  result=$($IRCOMPILER -R /tmp/test_icmp_${cond}.ir 2>&1)
  if [ $? -eq 0 ]; then
    echo "${cond}: OK"
  else
    echo "${cond}: FAIL - ${result}"
  fi
done
