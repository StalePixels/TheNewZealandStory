# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := rules view flow acts scene1 scene2 scene3 scene4
SP_BANK_rules := 16
SP_BANK_view := 17
SP_BANK_flow := 18
SP_BANK_acts := 19
SP_BANK_scene1 := 44
SP_BANK_scene2 := 45
SP_BANK_scene3 := 46
SP_BANK_scene4 := 47
SP_PAGE_NAMES := boot disk
SP_PAGE_boot := 40
SP_PAGE_disk := 41

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_rules := 
SP_ASSETS_view := 
SP_ASSETS_flow := 
SP_ASSETS_acts := 
SP_ASSETS_scene1 := data/scenery1.bin
SP_ASSETS_scene2 := data/scenery2.bin
SP_ASSETS_scene3 := data/scenery3.bin
SP_ASSETS_scene4 := data/scenery4.bin
SP_ASSETS_boot := 
SP_ASSETS_disk := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank rules: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_rules) -o$@

# Bank view: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_view) -o$@

# Bank flow: 16K bank 18, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_flow)),$(TMP_DIR)/bank_flow.o)
$(TMP_DIR)/bank_flow.o: $(call sp_lst_files,src/flow/flow.lst) $(SP_ASSETS_flow) $(DEPS) | dirs
	$(SAY) "  CC    bank flow (src/flow/flow.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18 --constsegBANK_18 \
		--datasegBANK_18 --bsssegBANK_18 \
		$(SP_SRCS_flow) -o$@

# Bank acts: 16K bank 19, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_acts)),$(TMP_DIR)/bank_acts.o)
$(TMP_DIR)/bank_acts.o: $(call sp_lst_files,src/acts/acts.lst) $(SP_ASSETS_acts) $(DEPS) | dirs
	$(SAY) "  CC    bank acts (src/acts/acts.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19 --constsegBANK_19 \
		--datasegBANK_19 --bsssegBANK_19 \
		$(SP_SRCS_acts) -o$@

# Bank scene1: 16K bank 44, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_scene1)),$(TMP_DIR)/bank_scene1.o)
$(TMP_DIR)/bank_scene1.o: $(call sp_lst_files,src/scene1/scene1.lst) $(SP_ASSETS_scene1) $(DEPS) | dirs
	$(SAY) "  CC    bank scene1 (src/scene1/scene1.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_44 --constsegBANK_44 \
		--datasegBANK_44 --bsssegBANK_44 \
		$(SP_SRCS_scene1) -o$@

# Bank scene2: 16K bank 45, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_scene2)),$(TMP_DIR)/bank_scene2.o)
$(TMP_DIR)/bank_scene2.o: $(call sp_lst_files,src/scene2/scene2.lst) $(SP_ASSETS_scene2) $(DEPS) | dirs
	$(SAY) "  CC    bank scene2 (src/scene2/scene2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_45 --constsegBANK_45 \
		--datasegBANK_45 --bsssegBANK_45 \
		$(SP_SRCS_scene2) -o$@

# Bank scene3: 16K bank 46, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_scene3)),$(TMP_DIR)/bank_scene3.o)
$(TMP_DIR)/bank_scene3.o: $(call sp_lst_files,src/scene3/scene3.lst) $(SP_ASSETS_scene3) $(DEPS) | dirs
	$(SAY) "  CC    bank scene3 (src/scene3/scene3.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_46 --constsegBANK_46 \
		--datasegBANK_46 --bsssegBANK_46 \
		$(SP_SRCS_scene3) -o$@

# Bank scene4: 16K bank 47, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_scene4)),$(TMP_DIR)/bank_scene4.o)
$(TMP_DIR)/bank_scene4.o: $(call sp_lst_files,src/scene4/scene4.lst) $(SP_ASSETS_scene4) $(DEPS) | dirs
	$(SAY) "  CC    bank scene4 (src/scene4/scene4.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_47 --constsegBANK_47 \
		--datasegBANK_47 --bsssegBANK_47 \
		$(SP_SRCS_scene4) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@
