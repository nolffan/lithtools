# talon: the LithTech "Talon" tools (AvP2 Editing Tools, Update 2) and the
# NOLF and AvP2 world processors, rebuilt from source.
#
#   make            build every reconstructed tool (build/build.mk)
#   make reference  install the shipped tools from your own disc images
#                   into out/reference/ (build/discs.py), and write their
#                   function tables (build/reference.sh)
#   make progress   score the build against the shipped binaries
#   make progress-ci  check the build against progress/hashes/: no disc
#                   images and no out/reference/ needed
#   make test       run the shipped tools and ours on the same inputs and
#                   compare what they write (tests/README.md)
#   make shell      a shell in the build container
#   make help       everything else
#
# Needs docker and the two submodules in the repository's ext/ (`git
# submodule update --init`): ext/toolchains/ (the compilers:
# ext/toolchains/README.md; this project uses msvc-6.00-8966 and
# msvc-6.00-9044, for NOLF's processor msvc-6.00-8447 and icl-4.0, and for
# the Softimage|3D exporters msvc-6.00-8447 and msvc-6.00-8168) and
# ext/tools/ (the reconstruction tools). make reference, make progress and
# make test also need your own disc images of the shipped tools: put them
# in isos/ at the root of the repository, or set LITHTOOLS_ISOS
# (build/discs.py says which). make and make progress-ci need none. Every
# step except build/discs.py (python3 on the host) runs in a throwaway container of the cjacksrc build
# image (Ubuntu 24.04 with 32-bit Wine), as you, with this directory mounted
# at /repo and ext/ at /ext, so that ../../ext is the same place in the
# container as out of it. TOOLS_PROJECT tells the tools that this directory,
# not the one above ext/, is their project (ext/tools/layout.py).

IMAGE ?= cjacksrc-build
JOBS  ?= $(shell nproc)

EXT := $(abspath $(CURDIR)/../../ext)
DOCKER_ARGS = --rm --init -u $(shell id -u):$(shell id -g) -e HOME=/tmp/home \
	-e TOOLS_PROJECT=/repo -v $(CURDIR):/repo -v $(EXT):/ext -w /repo
DOCKER_RUN = docker run $(DOCKER_ARGS) $(IMAGE)

TOOLCHAIN_FILES = $(addprefix $(EXT)/toolchains/,msvc-6.00-8966/BIN/cl.exe msvc-6.00-9044/BIN/cl.exe \
	msvc-6.00-8447/BIN/cl.exe msvc-6.00-8168/BIN/cl.exe icl-4.0/BIN/icl.exe)

.PHONY: all reference reference-if-needed progress progress-update progress-ci test shell clean help check-toolchain

all: check-toolchain
	$(DOCKER_RUN) make -f build/build.mk -j$(JOBS)

help:
	@echo "make            build every reconstructed tool"
	@echo "make reference  install the shipped tools from your disc images into out/reference/"
	@echo "make progress   score the build against them (COMPLETE=1, COVERED=1)"
	@echo "make progress-update  record the score in progress/ (ACCEPT_LOSSES=1)"
	@echo "make progress-ci      check the build against progress/hashes/ (no discs)"
	@echo "make test       behaviour tests against the shipped tools (TESTS=suite...)"
	@echo "make shell      a shell in the build container"
	@echo "make clean      remove out/ and every build output in src/"

check-toolchain:
	@for f in $(TOOLCHAIN_FILES); do [ -f $$f ] || { \
	  echo "missing $$f: build the compilers first (ext/toolchains/README.md:"; \
	  echo "  bash ext/toolchains/fetch.sh msvc-6.00-8966 msvc-6.00-9044 msvc-6.00-8447 msvc-6.00-8168 icl-4.0, in the build container)"; exit 1; }; done

# build/discs.py exits 3, with a message that says what to supply, if the
# disc images are not there; build/reference.sh os_ltdev (on the host too)
# links the 1998 sample worlds from an installed LithTech FTP dump, if any
reference:
	python3 -I build/discs.py install out/reference
	bash build/reference.sh os_ltdev
	$(DOCKER_RUN) bash build/reference.sh

# make reference, unless out/reference/ is already the pinned release files
# with their function tables
reference-if-needed:
	@if ! (cd out/reference 2>/dev/null && sha256sum --status -c ../../progress/reference.sha256 2>/dev/null) \
	    || ! ls out/reference/*-functions.csv >/dev/null 2>&1; then $(MAKE) --no-print-directory reference; fi

# what tools/evidence.py cannot ask git for in the container (talon is a
# directory of lithtools, whose .git is not mounted)
EVIDENCE_ENV = EVIDENCE_REVISION=$(shell git rev-parse HEAD 2>/dev/null) \
	EVIDENCE_MODIFIED=$(shell git status --porcelain --untracked-files=no . 2>/dev/null | wc -l) \
	EVIDENCE_SUBMODULES="$(shell git -C ../.. submodule status 2>/dev/null | sed 's/^ *//' | tr '\n' ';')"

progress: reference-if-needed
	$(DOCKER_RUN) env COMPLETE=$(COMPLETE) COVERED=$(COVERED) $(EVIDENCE_ENV) bash build/progress.sh check

progress-update: reference-if-needed
	$(DOCKER_RUN) env ACCEPT_LOSSES=$(ACCEPT_LOSSES) $(EVIDENCE_ENV) bash build/progress.sh update

progress-ci:
	$(DOCKER_RUN) bash build/progress.sh ci

test: reference-if-needed
	docker run $(DOCKER_ARGS) -e CONTROL $(IMAGE) bash tests/run.sh $(TESTS)

shell:
	docker run -it $(DOCKER_ARGS) $(IMAGE) bash

clean:
	rm -rf out .build .wine
	find src -depth -type d -iname built -exec rm -rf {} +
