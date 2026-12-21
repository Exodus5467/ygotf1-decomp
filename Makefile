# usage: make MODULE=libhtml_view   (default)   | make MODULE=... check   | make VERSION=us MODULE=... check
MODULE ?= libhtml_view
# VERSION = jp (default: ULJM-05151, the original) | us (ULUS-10136) | eu (ULES-00600). Same targets; every version has
# its own ELFs (build/<v>/elf), symbols/<v>, config/<v>, asm/<v>, objects under build/<v> (tools/version.py).
# The C sees -DVERSION=VERSION_<V> and the force-included include/version.h (VERSION_JP < VERSION_US < VERSION_EU).
VERSION ?= jp
override VERSION := $(shell echo $(VERSION) | tr A-Z a-z)
ifeq ($(filter $(VERSION),jp us eu),)
$(error VERSION=$(VERSION): expected jp, us or eu)
endif
export VERSION
B       := build/$(VERSION)
ELFDIR  := build/$(VERSION)/elf
SYMDIR  := symbols/$(VERSION)
CFGDIR  := config/$(VERSION)
ASMDIR  := asm/$(VERSION)
ASSETDIR:= assets/$(VERSION)
PSPDEV ?= $(HOME)/opt/pspdev
AS      := $(PSPDEV)/bin/psp-as
LD      := $(PSPDEV)/bin/psp-ld
OBJCOPY := $(PSPDEV)/bin/psp-objcopy
MWCC    := tools/mwcc.sh
# -D before -include: mwcc reads the forced include where it appears on the command line
VERSION_CFLAGS := -DVERSION=VERSION_$(shell echo $(VERSION) | tr a-z A-Z) -include version.h
$(foreach r,$(shell python3 tools/version.py --make-flags $(MODULE)),$(eval $(subst |, ,$(r))))
MWCC_FLAGS ?= $(MWCC_OPT) -sdatathreshold 0 -i include
MWCC_FLAGS += $(VERSION_CFLAGS)
ASFLAGS := -march=allegrex -mabi=eabi -EL -I include -I $(ASMDIR)/$(MODULE)
SPLAT   := .venv/bin/splat

TARGET   := $(ELFDIR)/$(MODULE).elf
LD_SCRIPT:= $(B)/$(MODULE).ld
OUT      := $(B)/$(MODULE).rebuilt.elf

ASM_SRCS := $(shell find $(ASMDIR)/$(MODULE) -name '*.s' 2>/dev/null)
ifeq ($(VERSION),us)
C_SRCS   := $(shell find src/$(MODULE) -name '*.c' 2>/dev/null)
else
# derived versions: only the files whose functions and data are unchanged there (config/<v>/ranges.json); the rest is asm
C_SRCS   := $(shell python3 tools/region_srcs.py $(MODULE))
endif
BIN_SRCS := $(shell find $(ASSETDIR)/$(MODULE) -maxdepth 1 -name '*.bin' 2>/dev/null)
ASM_OBJS := $(ASM_SRCS:%.s=$(B)/%.s.o)
C_OBJS   := $(C_SRCS:%.c=$(B)/%.c.o)
BIN_OBJS := $(BIN_SRCS:%.bin=$(B)/%.bin.o)

# split first in a sub-make: the object lists above are computed when the Makefile is parsed,
# so the asm files must already exist when the link rule is evaluated.
# The splat config is refreshed from the @range/@asm headers first and rewritten only when it changes: after a
# promotion (an `// @asm` line removed) the yaml changes, so the module is re-split and the stale .s of the
# promoted function is not linked next to its C (which failed with "multiple definition").
all:
	@mkdir -p $(B)
	@python3 tools/splat_config.py $(MODULE) > $(B)/$(MODULE).yaml.new
	@cmp -s $(B)/$(MODULE).yaml.new $(CFGDIR)/$(MODULE).yaml && rm -f $(B)/$(MODULE).yaml.new \
	  || { mv $(B)/$(MODULE).yaml.new $(CFGDIR)/$(MODULE).yaml; echo "$(CFGDIR)/$(MODULE).yaml regenerated"; }
	$(MAKE) --no-print-directory $(LD_SCRIPT)
	$(MAKE) --no-print-directory $(OUT)

check: all
	python3 tools/compare_sections.py $(TARGET) $(OUT)

$(LD_SCRIPT): $(CFGDIR)/$(MODULE).yaml tools/fix_ld.py
	python3 tools/splat_symbols.py $(MODULE) > $(B)/$(MODULE).syms.txt
	rm -rf $(ASMDIR)/$(MODULE)
	$(SPLAT) split $<
	@# ponytail: spimdisasm emits N64-style `.set gp=64`; psp-as (32-bit) rejects it
	find $(ASMDIR)/$(MODULE) -name '*.s' -exec sed -i '/^\.set gp=64/d' {} +
	python3 tools/fix_asm.py $(AS) $(ASFLAGS) -- $$(find $(ASMDIR)/$(MODULE) -name '*.s')
	python3 tools/fix_ld.py $(CFGDIR)/$(MODULE).yaml $(LD_SCRIPT)

$(B)/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<
	@python3 tools/min_align.py $@

$(B)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(MWCC) $(MWCC_FLAGS) -c $< -o $@
	@python3 tools/rename_sections.py $@
	@python3 tools/min_align.py $@
	@python3 tools/pool_lits.py $(MODULE) $< $@
$(C_OBJS): $(wildcard $(CFGDIR)/flags.json)

# GCC-track objects (// @cc gcc) also depend on the GCC wrapper/peephole, and a <lib>_gcc.c on the <lib>.c it includes
GCC_SRCS := $(shell grep -l '@cc gcc' $(C_SRCS) /dev/null 2>/dev/null)
$(GCC_SRCS:%.c=$(B)/%.c.o): tools/psp_gcc.sh tools/psp_gcc_peep.py $(wildcard tools/ext/psp_gcc_insand.so)
$(foreach s,$(filter %_gcc.c,$(GCC_SRCS)),$(if $(wildcard $(s:_gcc.c=.c)),$(eval $(B)/$(s).o: $(s:_gcc.c=.c))))

# a blob in EHP_OVERRIDE (tools/ehp_embed.py repack) replaces the carved asset of the same name; an object that
# changes size no longer fits the original layout, so `check` then fails by design (modded builds skip it)
EHP_OVERRIDE ?= $(B)/ehp
$(foreach b,$(BIN_SRCS),$(eval $(B)/$(b:.bin=.bin.o): $(wildcard $(EHP_OVERRIDE)/$(notdir $(b)))))
$(B)/%.bin.o: %.bin
	@mkdir -p $(dir $@)
	@o=$(EHP_OVERRIDE)/$(notdir $<); if [ -f $$o ]; then echo "$< <- $$o"; $(LD) -r -b binary -o $@ $$o; else $(LD) -r -b binary -o $@ $<; fi
	@python3 tools/min_align.py $@

$(OUT): $(LD_SCRIPT) $(ASM_OBJS) $(C_OBJS) $(BIN_OBJS)
	$(LD) -EL -T $(LD_SCRIPT) -Map $(B)/$(MODULE).map -o $@ $(ASM_OBJS) $(C_OBJS) $(BIN_OBJS)

clean:
	rm -rf $(B)/asm/$(MODULE) $(B)/src/$(MODULE) $(B)/assets/$(MODULE) $(OUT) $(B)/$(MODULE).map $(LD_SCRIPT) $(ASMDIR)/$(MODULE) $(ASSETDIR)/$(MODULE)

.PHONY: all check check-all clean verify ehppack ehp-verify host-check host-lto host-warn host-link host-run

check-all:
	@for m in $$(ls $(ELFDIR) | sed 's/\.elf$$//'); do printf '%s: ' $$m; $(MAKE) --no-print-directory MODULE=$$m check 2>&1 | tail -1; done

# full gate before a commit: regenerate the splat config from the @range/@data headers, re-split,
# check $(MODULE), refresh the generated imports of every symbols file, check all modules.
verify:
	rm -rf $(B)/asm/$(MODULE)
	@$(MAKE) --no-print-directory check 2>&1 | tail -1 | grep -qx MATCH || { echo "$(MODULE) BAD"; exit 1; }
	python3 tools/link_map.py $(ELFDIR) $(SYMDIR) tools/psp_nids.txt >/dev/null
	python3 tools/asm_status.py
	@n=$$($(MAKE) --no-print-directory check-all 2>&1 | grep -c ': MATCH$$'); t=$$(ls $(ELFDIR)/*.elf | wc -l); \
	  [ "$$n" = "$$t" ] || { echo "check-all $$n/$$t"; exit 1; }; echo "ALL MATCH"

# embedded EHP archives of BOOT (`ld -r -b binary` blobs): build xan1242's ehppack and check that it
# rebuilds each one byte for byte (tools/ehp_embed.py; source in ext/ehppack, gitignored third-party code)
EHPPACK_SRC ?= ext/ehppack/ehppack/ehppack.cpp
ehppack: tools/ext/ehppack

tools/ext/ehppack: $(EHPPACK_SRC)
	g++ -w -O1 -fpermissive -std=gnu++14 -o $@ $<

ehp-verify: tools/ext/ehppack
	python3 tools/ehp_embed.py --version $(VERSION) verify

# the PC port is built from the US version until every JP file has C (HOST_VERSION=jp|us|eu)
HOST_VERSION ?= us
HOST_CFLAGS := -DVERSION=VERSION_$(shell echo $(HOST_VERSION) | tr a-z A-Z) -include version.h
# every src/<module>/**/*.c (files may follow the original source tree in subfolders)
HOST_SRCS := $(shell find src -name '*.c' | sort)

# port gate (phase 5): every src/*.c through the host gcc as the PSP sees it (32-bit, NON_MATCHING drafts);
# prints the files that do not compile and their count (docs/port_survey.md)
host-check:
	@n=0; for f in $(HOST_SRCS); do gcc -m32 -std=gnu89 -fsyntax-only -w -DNON_MATCHING $(HOST_CFLAGS) -Iinclude -I$$(dirname $$f) $$f \
	  >/dev/null 2>&1 || { echo "FAIL $$f"; n=$$((n+1)); }; done; echo "host-check: $$n file(s) fail"

# port gate (phase 5): every src/*.c with gcc -flto, linked together (-r) so that -Wlto-type-mismatch compares each
# declaration with the definition across files and modules; tools/lto_mismatch.py prints the count per class
# (severe = argument count, float position, struct by value, float return; docs/port_survey.md)
host-lto:
	@rm -rf build/host-lto; mkdir -p build/host-lto; for f in $(HOST_SRCS); do \
	  gcc -m32 -std=gnu89 -w -O0 -flto -fno-builtin -DNON_MATCHING $(HOST_CFLAGS) -Iinclude -I$$(dirname $$f) -c $$f \
	  -o build/host-lto/$$(basename $$(dirname $$f)).$$(basename $$f .c).o || echo "FAIL $$f"; done
	@gcc -m32 -flto -r -nostdlib -Wlto-type-mismatch build/host-lto/*.o -o build/host-lto/all.o 2> build/host-lto/lto.log; \
	  python3 tools/lto_mismatch.py build/host-lto/lto.log

# port gate (phase 5): gcc -Wall -Wextra over every src/*.c (32-bit, NON_MATCHING drafts), minus the classes that are
# matching idioms or type noise; prints the count per warning class (full log in build/host-warn.log;
# docs/port_survey.md, step 3)
HOST_WARN := -Wall -Wextra -Wno-parentheses -Wno-missing-field-initializers -Wno-missing-braces -Wno-cast-function-type \
  -Wno-unterminated-string-initialization -Wno-builtin-declaration-mismatch -Wno-unknown-pragmas -Wno-comment \
  -Wno-unused -Wno-sign-compare -Wno-unused-parameter
host-warn:
	@for f in $(HOST_SRCS); do gcc -m32 -std=gnu89 -fsyntax-only $(HOST_WARN) -DNON_MATCHING $(HOST_CFLAGS) -Iinclude -I$$(dirname $$f) $$f; \
	  done > build/host-warn.log 2>&1; grep -o '\[-W[a-z-]*\]' build/host-warn.log | sort | uniq -c | sort -rn

# port step 4a: every module (host objects + its data from the ELF, tools/host_data.py) linked into one 32-bit
# executable with platform/pc (firmware stubs, tools/host_stubs.py); prints the undefined/duplicate counts (0/0 is the
# gate; docs/port_survey.md, "Passo 4a")
host-link:
	@python3 tools/host_link.py

# port step 4b: build/host/tagforce runs HOST_RUN_SECONDS on the extracted ISO (TAGFORCE_ROOT, default extracted/)
# and must still be running at the end (timeout's 124); the log, with every file opened, goes to build/host/run.log;
# headless by default (TAGFORCE_HEADLESS=0 shows the window)
HOST_RUN_SECONDS ?= 60
host-run: host-link
	@TAGFORCE_ROOT=$${TAGFORCE_ROOT:-extracted} TAGFORCE_HEADLESS=$${TAGFORCE_HEADLESS:-1} timeout $(HOST_RUN_SECONDS) build/host/tagforce > build/host/run.log 2>&1; \
	  r=$$?; [ $$r = 124 ] && echo "host-run: alive after $(HOST_RUN_SECONDS) s" || { echo "host-run: exit $$r (build/host/run.log)"; exit 1; }
