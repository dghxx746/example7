#!/bin/bash
IRCOMP=/home/code/exp04-minic-expr/tools/IRCompiler/Linux-x86_64/Ubuntu-22.04/IRCompiler
cat > /tmp/t2.ir << 'EOF'
define i32 @main()
{
declare i32 %l0
declare i32 %l1
declare i32 %l2
declare i1 %t3
entry
%l1 = 10
%l2 = 20
%t3 = icmp ne %l1,%l2
br %t3, label .L4, label .L5
.L4:
%l0 = 1
br label .L6
.L5:
%l0 = 0
.L6:
exit %l0
}
EOF
$IRCOMP -R /tmp/t2.ir 2>&1
echo "exit=$?"
