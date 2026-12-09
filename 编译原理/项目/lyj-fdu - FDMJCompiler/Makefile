RM       = rm -rf
CLANG    = clang-14
LLVMLINK = llvm-link-14
LLI      = lli-14
ARMCC    = arm-linux-gnueabihf-gcc
QEMU     = qemu-arm

MAKEFLAGS = --no-print-directory

TESTS_DIR = test

.PHONY: build clean veryclean rebuild runllvm runarm

build:
	@cmake -G Ninja -B build \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX=build; \
	cd build; \
	ninja; \
	ninja install; \
	cd ..; \
	mkdir -p build/extlib; \
	$(CLANG) -S -emit-llvm extlib/libsysy64.c -o build/extlib/libsysy64.ll; \
	$(ARMCC) -mcpu=cortex-a72 -S extlib/libsysy32.c -o build/extlib/libsysy32.s; \

clean: 
	@cd $(TESTS_DIR); \
	$(RM) *.output *.ll *.s *.out *.ast *.irp *.stm *.liv; \
	cd ..

veryclean: clean
	@$(RM) build

rebuild: veryclean build

runllvm: clean
	@cd $(TESTS_DIR); \
	for file in $$(ls .); do \
		if [ "$${file##*.}" = "fmj" ]; then \
			echo "COMPILE $${file%%.*}"; \
			../build/bin/LLVMCompiler "$${file%%.*}".ll < "$${file%%.*}".fmj > "$${file%%.*}".ll.output; \
			$(LLVMLINK) --opaque-pointers "$${file%%.*}".ll ../build/extlib/libsysy64.ll -S -o "$${file%%.*}".ll.ll; \
			echo "EXECUTE $${file%%.*}"; \
			$(LLI) -opaque-pointers "$${file%%.*}".ll.ll; echo $$?; \
		fi \
	done; \
	cd ..

runarm: clean
	@cd $(TESTS_DIR); \
	for file in $$(ls .); do \
		if [ "$${file##*.}" = "fmj" ]; then \
			echo "COMPILE $${file%%.*}"; \
			../build/bin/ARMCompiler "$${file%%.*}".s < "$${file%%.*}".fmj > "$${file%%.*}".s.output; \
			$(ARMCC) -mcpu=cortex-a72 "$${file%%.*}".s ../build/extlib/libsysy32.s --static -o "$${file%%.*}".out; \
			echo "EXECUTE $${file%%.*}"; \
			$(QEMU) -B 0x1000 "$${file%%.*}".out; echo $$?; \
		fi \
	done; \
	cd ..
