.code
	send_hypercall proc
		mov rdx, [rcx + 8]
		mov r8,  [rcx + 16]
		mov r9,  [rcx + 24]
		mov r10, [rcx + 32]
		mov r11, [rcx + 40]
		mov rcx, [rcx]
		cpuid
		ret
	send_hypercall endp

	; IDTR is readable from ring 3. On Windows the IDT lives in ntoskrnl's
	; data section, so its base is a KASLR anchor when the OS zeroes the
	; module bases returned by SystemModuleInformation / EnumDeviceDrivers.
	get_idt_base proc
		sub rsp, 10h
		sidt [rsp]
		mov rax, [rsp + 2]
		add rsp, 10h
		ret
	get_idt_base endp
end
