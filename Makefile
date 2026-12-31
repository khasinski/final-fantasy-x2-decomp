# Host-side helpers. The period compilers are 32-bit x86 Linux binaries, so
# anything that compiles runs inside the ffx2-decomp Docker image.
DOCKER = docker run --rm -it -v "$(CURDIR)":/work ffx2-decomp
DOCKER_RUN = docker run --rm --network none -v "$(CURDIR)":/work ffx2-decomp
SPLAT_PYTHON = $(if $(wildcard .venv/bin/python),.venv/bin/python,$(DOCKER_RUN) python3)

.PHONY: image split shell build extract-overlays verify-overlays clean

image:
	docker build -t ffx2-decomp .

split:
	$(SPLAT_PYTHON) -m splat split config/SLES_518.15.yaml --disassemble-all
	python3 -P tools/split_rodata.py
	python3 -P tools/eeasm.py asm/nonmatchings build/ee_asm
	python3 -P tools/eeasm.py asm/matchings build/ee_asm --handwritten-only

shell:
	$(DOCKER) bash

# Full pipeline in the container: split -> ninja -> compare with the original.
build: split
	$(DOCKER_RUN) sh -c "python3 configure.py && ninja"

extract-overlays:
	$(DOCKER_RUN) python3 tools/extract_overlays.py

verify-overlays:
	$(DOCKER_RUN) python3 overlays/verify_overlays.py

clean:
	rm -rf build asm assets build.ninja .ninja_log
