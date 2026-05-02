#!/bin/bash
IRCOMP=/home/code/exp04-minic-expr/tools/IRCompiler/Linux-x86_64/Ubuntu-22.04/IRCompiler
for cond in eq ne sgt sge sle ult ugt ule uge; do
  cat > /tmp/t.ir << EOF
define i32 @main()
{
declare i32 %l0
declare i32 %l1
declare i32 %l2
declare i1 %t3
entry
%l1 = 10
%l2 = 20
%t3 = icmp $cond %l1,%l2
%l0 = %t3
br label .L4
.L4:
exit %l0
}
EOF
  echo -n "$cond: "
  $IRCOMP -R /tmp/t.ir 2>&1 | head -1
done
