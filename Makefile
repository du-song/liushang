# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
# Both the panel and the device share generated score and font headers.
.NOTPARALLEL:
.PHONY: all prepare generator sim test firmware package dist
BANK ?= core
all: sim

prepare:
	python3 tools/prepare.py --bank $(BANK)

generator: prepare
	cd generator && bash compile.sh && python3 pack.py

sim: generator
	bash tools/sim.sh

.PHONY: rfm1
rfm1: sim
	python3 rfm1/build.py

test: sim
	python3 upstream/src/tools/sizhu_engine.py
	python3 upstream/src/sizhu-engine/tools/check.py --felucca upstream/src
	python3 tools/voices_test.py
	$(CC) -std=c99 -O2 -Wall -Wextra -Werror tools/scenery_test.c -o .build/scenery-test
	.build/scenery-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tools/slot_test.c -o .build/slot-test
	.build/slot-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Iupstream/src/firmware tools/resume_test.c -o .build/resume-test
	.build/resume-test
	python3 tools/collection_test.py
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -I.build tools/arrangement_test.c -o .build/arrangement-test
	.build/arrangement-test
	$(CC) -std=gnu11 -O2 -DSIZHU_RELEASE -DFELUCCA_CPU2=0 -I.build \
	    -Iupstream/src/tests -Iupstream/src/build/gen -Iupstream/src/firmware/src \
	    -Iupstream/src/firmware/hal -Iupstream/src/firmware/bsp/chip \
	    -Iupstream/src/firmware/bsp/boards/fm1 tools/elite_test.c -lm -o .build/elite-test
	.build/elite-test
	node sim/check.cjs
	node sim/share-test.cjs
	cd generator && node check.cjs

.PHONY: smk37-elite
firmware package smk37-elite: prepare
	mkdir -p .build
	cd generator && python3 pack.py
	node tools/score.cjs
	python3 tools/font.py $(if $(filter smk37-elite,$@),--elite)
	python3 tools/device.py $(if $(filter package,$@),--package) $(if $(filter smk37-elite,$@),--smk37-elite)

dist: sim package
	mkdir -p dist
	cp .build/liushang-ls10.fwsc .build/SHA256SUMS dist/
	node tools/lcd.cjs

.PHONY: test-install
test-install: dist
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror tools/slot_test.c -o .build/slot-test
	.build/slot-test
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -Iupstream/src/firmware tools/update_test.c -o .build/update-test
	.build/update-test
	node tools/lcd.cjs --update

.PHONY: miaui
miaui: sim
	bash miaui/sdk.sh
	bash miaui/build.sh

.PHONY: handhelds
handhelds: miaui
	bash miaui/variants.sh
	python3 miaui/packages.py
	python3 miaui/test-launchers.py
