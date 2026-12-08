SET PATH=D:\Administrator\Documents\ARM\ARMCC\Bin;C:\WINDOWS\system32;C:\WINDOWS;C:\WINDOWS\System32\Wbem;C:\WINDOWS\System32\WindowsPowerShell\v1.0\;C:\WINDOWS\System32\OpenSSH\;D:\Git\cmd;C:\Users\Administrator\AppData\Local\Microsoft\WindowsApps;C:\Users\Administrator\AppData\Local\Programs\Microsoft VS Code\bin;C:\Users\Administrator\AppData\Local\Programs\Microsoft VS Code\bin\copilot-shim
SET CPU_TYPE=STM32F103ZE
SET CPU_VENDOR=STMicroelectronics
SET UV2_TARGET=´úÂëÄ£°å
SET CPU_CLOCK=0x00B71B00
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmAsm" --Via "..\..\output\startup_stm32f10x_hd._ia"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\core_cm3.__i"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\system_stm32f10x.__i"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\misc.__i"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\stm32f10x_gpio.__i"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\stm32f10x_rcc.__i"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\main.__i"
"D:\Administrator\Documents\ARM\ARMCC\Bin\ArmLink" --Via "..\..\Output\ISO-STM32.lnp"
"D:\Administrator\Documents\ARM\ARMCC\Bin\fromelf.exe" "..\..\Output\ISO-STM32.axf" --i32combined --output "..\..\Output\ISO-STM32.hex"
