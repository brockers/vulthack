# This makefile is for unix and it's clones only.
# This makefile is meant for developers and people wanting
# to experiment with vulthack only. It is NOT meant for system
# installation, nor is it meant for building the game for
# final gameplay. If you want to play vulthack either check if
# your distribution of unix has a port for it, or if you are
# comfortable with system installation yourself then read and
# follow the instructions of INSTALL_unix in the doc directory

GAME = vulthack
GAMEDEF = VULTHACK
NETHACK = eye
GAMENETHACK = $(GAME)
DATE := $(shell date +%Y%m%d%H%M%S)
GITVERSION := $(shell git-rev-list --all -1)
VERSION = snapshot-$(GITVERSION)-$(DATE)
RELEASE = 1
FULLNAME = $(GAME)-$(VERSION)
DISTDIR = dist/$(FULLNAME)
OS = ${shell case `uname -s` in *CYGWIN*|*MINGW*|*MSYS*|*Windows*) echo "win32" ;; *) echo "unix" ;; esac}
CWD = $(shell pwd)
TESTDIR = $(CWD)/testdir
DMGDIR = $(CWD)/dmgdir
INSTPREFIX = $$HOME/$(GAME)
MD5 = md5sum
SHA256 = sha256sum

help:
	@echo "to build NetHack in your home directory: $(MAKE) nethack-home"
	@echo "to run the unit tests:                   $(MAKE) test"
	@echo "to test the code that needs the game:    $(MAKE) gametest"
	@echo "to play the game from scripts:           $(MAKE) smoke"

install:
	@echo "Nothing to do for 'install'"

home: nethack-home

# unit tests for the parts of the Vulthack interface that are plain
# logic; they need a C compiler and nothing else (see vulthack/tests)
test check:
	$(MAKE) -C vulthack/tests check

# play the whole game from scripts under a virtual display, in a copy built
# with the sanitizers; needs everything a real build needs, and Xvfb and
# xdotool (see vulthack/tests/smoke).  "make smoke SCENARIOS=20-move" runs one.
smoke:
	sh vulthack/tests/smoke/smoke.sh $(SCENARIOS)

# tests of the interface's code that needs the game linked in, in the
# same sanitizer build as "make smoke"; needs everything a real build
# needs, but no display (see vulthack/tests/game).
# "make gametest GAMETESTS=harness" runs one.
gametest:
	sh vulthack/tests/game/gametest.sh $(GAMETESTS)

# build the game and install it into testdir/; this needs everything a
# real build needs
test-build: test-build-$(OS)

test-build-win32:
	mingw-make-nethack.bat

test-build-unix: nethack-test

nethack-home: nethack/Makefile nethack/win/$(GAME)
	@echo "Building and installing NetHack in "$(INSTPREFIX)/$(GAMENETHACK)dir
	@mkdir -p $(INSTPREFIX)/$(GAMENETHACK)dir
	@$(MAKE) PREFIX=$(INSTPREFIX) HACKDIR=$(INSTPREFIX)/$(GAMENETHACK)dir SHELLDIR=$(INSTPREFIX) \
	         -C nethack install >/dev/null

$(TESTDIR):
	@mkdir $(TESTDIR)

nethack-test: nethack/Makefile nethack/win/$(GAME) $(TESTDIR)
	@echo "Test building NetHack in "$(TESTDIR)/$(GAMENETHACK)dir
	@mkdir -p $(TESTDIR)/$(GAMENETHACK)dir
	@$(MAKE) PREFIX=$(TESTDIR) HACKDIR=$(TESTDIR)/$(GAMENETHACK)dir SHELLDIR=$(TESTDIR) \
	         -C nethack install >/dev/null

nethack/Makefile:
	@echo "Setup NetHack build environment ..."
	@cd nethack/sys/unix && sh setup.sh hints/linux-vulthack >/dev/null

nethack/win/$(GAME):
	@cd nethack/win && ln -s ../../$(GAME)

clean:
	-$(MAKE) -C nethack clean

spotless:
	-$(MAKE) -C nethack spotless
	-rm -rf dist/$(GAME)*
	-rm -rf snapshot

snapshot: $(DISTDIR)/$(FULLNAME)-full.tar.gz
	-mkdir snapshot
	-mv $(DISTDIR)/$(FULLNAME)-full.tar.gz* snapshot/.
	-rm -rf $(DISTDIR)

distfiles_targz: \
	$(DISTDIR)/$(FULLNAME)-full.tar.gz	\
	$(DISTDIR)/$(FULLNAME)-$(NETHACK).tar.gz

distfiles_tarbz2: \
	$(DISTDIR)/$(FULLNAME)-full.tar.bz2	\
	$(DISTDIR)/$(FULLNAME)-$(NETHACK).tar.bz2

distfiles_zip: \
	$(DISTDIR)/$(FULLNAME)-full.zip		\
	$(DISTDIR)/$(FULLNAME)-$(NETHACK).zip

distfiles_7z: \
	$(DISTDIR)/$(FULLNAME)-full.7z		\
	$(DISTDIR)/$(FULLNAME)-$(NETHACK).7z

distfiles_unixbin:	\
	$(DISTDIR)/Unix\ Installer/$(FULLNAME)-full_unix-$(RELEASE).bin.sh \
	$(DISTDIR)/Unix\ Installer/$(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh

distfiles: distfiles_targz distfiles_tarbz2 distfiles_zip distfiles_7z distfiles_unixbin

$(DISTDIR)/$(FULLNAME)-full.tar.gz: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); tar zcvf $(FULLNAME)-full.tar.gz $(FULLNAME)
	cd $(DISTDIR); $(MD5) $(FULLNAME)-full.tar.gz > $(FULLNAME)-full.tar.gz.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-full.tar.gz > $(FULLNAME)-full.tar.gz.sha256

$(DISTDIR)/$(FULLNAME)-$(NETHACK).tar.gz: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); tar zcvfh $(FULLNAME)-$(NETHACK).tar.gz $(FULLNAME)/nethack $(FULLNAME)/doc
	cd $(DISTDIR); $(MD5) $(FULLNAME)-$(NETHACK).tar.gz > $(FULLNAME)-$(NETHACK).tar.gz.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-$(NETHACK).tar.gz > $(FULLNAME)-$(NETHACK).tar.gz.sha256

$(DISTDIR)/$(FULLNAME)-full.tar.bz2: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); tar jcvf $(FULLNAME)-full.tar.bz2 $(FULLNAME)
	cd $(DISTDIR); $(MD5) $(FULLNAME)-full.tar.bz2 > $(FULLNAME)-full.tar.bz2.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-full.tar.bz2 > $(FULLNAME)-full.tar.bz2.sha256

$(DISTDIR)/$(FULLNAME)-$(NETHACK).tar.bz2: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); tar jcvfh $(FULLNAME)-$(NETHACK).tar.bz2 $(FULLNAME)/nethack $(FULLNAME)/doc
	cd $(DISTDIR); $(MD5) $(FULLNAME)-$(NETHACK).tar.bz2 > $(FULLNAME)-$(NETHACK).tar.bz2.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-$(NETHACK).tar.bz2 > $(FULLNAME)-$(NETHACK).tar.bz2.sha256

$(DISTDIR)/$(FULLNAME)-full.zip: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); zip -y -r -9 $(FULLNAME)-full.zip $(FULLNAME)
	cd $(DISTDIR); $(MD5) $(FULLNAME)-full.zip > $(FULLNAME)-full.zip.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-full.zip > $(FULLNAME)-full.zip.sha256

$(DISTDIR)/$(FULLNAME)-$(NETHACK).zip: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); zip -r -9 $(FULLNAME)-$(NETHACK).zip $(FULLNAME)/nethack $(FULLNAME)/doc
	cd $(DISTDIR); $(MD5) $(FULLNAME)-$(NETHACK).zip > $(FULLNAME)-$(NETHACK).zip.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-$(NETHACK).zip > $(FULLNAME)-$(NETHACK).zip.sha256

$(DISTDIR)/$(FULLNAME)-full.7z: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); 7z a -y -r -mx=9 $(FULLNAME)-full.7z $(FULLNAME)
	cd $(DISTDIR); $(MD5) $(FULLNAME)-full.7z > $(FULLNAME)-full.7z.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-full.7z > $(FULLNAME)-full.7z.sha256

$(DISTDIR)/$(FULLNAME)-$(NETHACK).7z: $(DISTDIR)/$(FULLNAME)
	cd $(DISTDIR); 7z a -y -r -mx=9 $(FULLNAME)-$(NETHACK).7z $(FULLNAME)/nethack $(FULLNAME)/doc
	cd $(DISTDIR); $(MD5) $(FULLNAME)-$(NETHACK).7z > $(FULLNAME)-$(NETHACK).7z.md5
	cd $(DISTDIR); $(SHA256) $(FULLNAME)-$(NETHACK).7z > $(FULLNAME)-$(NETHACK).7z.sha256

$(DISTDIR)/Unix\ Installer: $(DISTDIR)
	mkdir $(DISTDIR)/Unix\ Installer

$(DISTDIR)/Unix\ Installer/$(FULLNAME)-full_unix-$(RELEASE).bin.sh: $(DISTDIR)/$(FULLNAME) $(DISTDIR)/Unix\ Installer
	cd $(DISTDIR); makeself $(FULLNAME) Unix\ Installer/$(FULLNAME)-full_unix-$(RELEASE).bin.sh $(FULLNAME) "make home"
	cd $(DISTDIR)/Unix\ Installer; $(MD5) $(FULLNAME)-full_unix-$(RELEASE).bin.sh > $(FULLNAME)-full_unix-$(RELEASE).bin.sh.md5
	cd $(DISTDIR)/Unix\ Installer; $(SHA256) $(FULLNAME)-full_unix-$(RELEASE).bin.sh > $(FULLNAME)-full_unix-$(RELEASE).bin.sh.sha256

$(DISTDIR)/Unix\ Installer/$(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh: $(DISTDIR)/$(FULLNAME) $(DISTDIR)/Unix\ Installer
	cd $(DISTDIR); makeself $(FULLNAME) Unix\ Installer/$(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh $(FULLNAME) "make nethack-home"
	cd $(DISTDIR)/Unix\ Installer; $(MD5) $(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh > $(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh.md5
	cd $(DISTDIR)/Unix\ Installer; $(SHA256) $(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh > $(FULLNAME)-$(NETHACK)_unix-$(RELEASE).bin.sh.sha256

$(DISTDIR)/$(FULLNAME): $(DISTDIR)
	git-submodule init
	git-submodule update
	git clone ./ $@
	rm -rf $@/nethack
	git clone ./nethack/ $@/nethack
	rm -rf $@/.git
	rm -rf $@/.gitmodules
	rm -rf $@/nethack/.git
	echo "#define VH_PORT_VERSION \"$(VERSION)\"">$@/$(GAME)/vh_version.h
	ln -s ../../$(GAME) $@/nethack/win/$(GAME)

$(DISTDIR):
	mkdir -p $(DISTDIR)
	
nethack-dmg:
	@echo "Building nethack dmg"
	@mkdir -p $(TESTDIR)/nethack $(DMGDIR)
	@$(MAKE) PREFIX=$(TESTDIR)/nethack/ GAMEPERM=0755 CHOWN=true CHGRP=true -C nethack install >/dev/null
	@chmod +x dist/macosx/makedmg-nethack
	@dist/macosx/makedmg-nethack $(TESTDIR)/nethack/games $(DMGDIR) dist/macosx $(VERSION) $(NETHACK) $(RELEASE)
	@echo "dmg should now be located in $(DMGDIR)"
