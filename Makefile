# SPDX-License-Identifier: AGPL-3.0-only
.PHONY: all prepare web sim test firmware dist
all: sim

prepare:
	python3 tools/prepare.py

web: prepare
	cd web && bash compile.sh && python3 pack.py

sim: web
	bash tools/sim.sh

test: sim
	node sim/check.cjs
	cd web && node check.cjs

firmware: prepare
	mkdir -p .build
	cd web && python3 pack.py --score
	node tools/score.cjs
	node tools/art.cjs
	python3 tools/font.py
	python3 tools/device.py

dist: sim firmware
	mkdir -p dist
	cp Liushang.html Liushang-FM1.html Liushang-source.zip dist/
	cp .build/liushang.bin dist/liushang-dev.bin
