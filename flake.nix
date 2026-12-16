{
  description = "xdyn — zig/libc++ development shell";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

    # The closure sources: keep in sync with tools/deps/fetch-sources.sh. `refs/tags/` is spelled
    # out because a bare ref resolves as a branch.
    src-yaml-cpp   = { url = "github:jbeder/yaml-cpp/yaml-cpp-0.9.0"; flake = false; };
    src-googletest = { url = "github:google/googletest/v1.18.0";      flake = false; };
    src-hdf5       = { url = "github:HDFGroup/hdf5/2.2.0";            flake = false; };
    src-grpc       = { url = "git+https://github.com/grpc/grpc?ref=refs/tags/v1.85.1&submodules=1"; flake = false; };
    src-boost      = { url = "tarball+https://archives.boost.io/release/1.92.0/source/boost_1_92_0.tar.bz2"; flake = false; };
  };

  outputs = { self, nixpkgs, ... }@inputs:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };

      # Closures wrap tools/deps/ rather than reimplement it. stdenvNoCC keeps every compiler but
      # zig out; src is the recipes alone, so neither an xdyn edit nor a new asset hash invalidates them.
      depsRecipes = pkgs.lib.fileset.toSource {
        root = ./tools/deps;
        fileset = pkgs.lib.fileset.difference ./tools/deps (pkgs.lib.fileset.unions [
          ./tools/deps/assets.sha256 ./tools/deps/pack.sh
        ]);
      };
      sandboxPrelude = ''
        export HOME=$TMPDIR/home
        export ZIG_GLOBAL_CACHE_DIR=$TMPDIR/zig XDG_CACHE_HOME=$TMPDIR/cache
        export WINEPREFIX=$TMPDIR/wine WINEDEBUG=-all
        mkdir -p $HOME $ZIG_GLOBAL_CACHE_DIR $XDG_CACHE_HOME $WINEPREFIX

        # Copied, since the recipes build inside $SRC. u+w keeps the exec bit b2's bootstrap needs.
        export XDYN_DEPS_SRC=$TMPDIR/src
        mkdir -p $XDYN_DEPS_SRC
        cp -r ${inputs.src-yaml-cpp}   $XDYN_DEPS_SRC/yaml-cpp
        cp -r ${inputs.src-googletest} $XDYN_DEPS_SRC/googletest
        cp -r ${inputs.src-hdf5}       $XDYN_DEPS_SRC/hdf5
        cp -r ${inputs.src-grpc}       $XDYN_DEPS_SRC/grpc
        cp -r ${inputs.src-boost}      $XDYN_DEPS_SRC/boost_1_92_0
        chmod -R u+w $XDYN_DEPS_SRC
      '';

      # Static protoc and grpc_cpp_plugin: a closure's own are dynamic, which a sandbox can't run.
      # Built here to build the closures, to be packed, and for `.#built`; xdyn builds with the fetched asset.
      hostTools = pkgs.stdenvNoCC.mkDerivation {
        pname = "lxdyn-deps-host-tools";
        version = "1.85.1";
        src = depsRecipes;
        nativeBuildInputs = [ pkgs.zig pkgs.cmake pkgs.ninja pkgs.nasm pkgs.git pkgs.llvm ];
        dontFixup = true;
        buildPhase = ''
          runHook preBuild
          ${sandboxPrelude}
          export XDYN_DEPS=$out XDYN_DEPS_HOST=$out
          sh ./fetch-sources.sh
          sh ./build-host-tools.sh
          runHook postBuild
        '';
        installPhase = "runHook preInstall; runHook postInstall";
        meta.description = "protoc and grpc_cpp_plugin for the build machine, static";
      };

      mkClosure = { triple, host ? null, emulators ? [ ], steps ? null }:
        pkgs.stdenvNoCC.mkDerivation {
          pname = "libcxx-deps-${triple}";
          version = "1.85.1-1.92.0-2.2.0";   # grpc-boost-hdf5
          src = depsRecipes;
          nativeBuildInputs = [ pkgs.zig pkgs.cmake pkgs.ninja pkgs.nasm pkgs.git pkgs.llvm ] ++ emulators;
          # Fixup's binutils strip silently skips foreign-target archives.
          dontFixup = true;
          buildPhase = ''
            runHook preBuild
            ${sandboxPrelude}
            export XDYN_DEPS=$out
            ${if host == null then "" else "export XDYN_DEPS_HOST=${host}"}
            ${if steps == null then "" else "export XDYN_DEPS_STEPS='${steps}'"}
            sh ./build-all.sh ${triple}
            runHook postBuild
          '';
          installPhase = "runHook preInstall; runHook postInstall";
          meta.description = "xdyn C++ dependency closure, libc++, ${triple}";
        };

      closures = {
        host-tools = hostTools;

        # Sandbox smoke test: boost is the b2 step, gRPC (the hours) is left out.
        probe = mkClosure {
          triple = "x86_64-linux-gnu";
          host = hostTools;
          steps = "fetch-sources build-yaml-cpp build-gtest build-boost";
        };

        libcxx-deps-x86_64-linux-gnu = mkClosure { triple = "x86_64-linux-gnu"; host = hostTools; };
        libcxx-deps-x86_64-linux-musl = mkClosure { triple = "x86_64-linux-musl"; host = hostTools; };
        # b2 runs its configure probes, so foreign targets need their emulator.
        libcxx-deps-aarch64-linux-musl = mkClosure {
          triple = "aarch64-linux-musl";
          host = hostTools;
          emulators = [ pkgs.qemu ];
        };
        libcxx-deps-x86_64-windows-gnu = mkClosure {
          triple = "x86_64-windows-gnu";
          host = hostTools;
          emulators = [ pkgs.wine64 ];
        };
      };

      # The published closures, by the tag and hashes in assets.sha256.
      assetLines = pkgs.lib.splitString "\n" (builtins.readFile ./tools/deps/assets.sha256);
      assetTag = pkgs.lib.removePrefix "# tag: " (pkgs.lib.findFirst (pkgs.lib.hasPrefix "# tag: ")
        (throw "tools/deps/assets.sha256 has no '# tag:' line") assetLines);

      fetchAsset = flavor: asset:
        let
          line = pkgs.lib.findFirst (pkgs.lib.hasSuffix "  ${asset}")
            (throw "tools/deps/assets.sha256 has no entry for ${asset}") assetLines;
        in pkgs.stdenvNoCC.mkDerivation {
          name = "deps-${flavor}-${assetTag}";
          src = pkgs.fetchurl {
            url = "https://github.com/naval-group/lxdyn/releases/download/${assetTag}/${asset}";
            sha256 = builtins.head (pkgs.lib.splitString " " line);
          };
          nativeBuildInputs = [ pkgs.zstd ];
          buildCommand = ''
            mkdir $out
            zstd -d -q -c $src | tar -C $out -xf -
          '';
        };

      fetched = pkgs.lib.genAttrs
        [ "x86_64-linux-gnu" "x86_64-linux-musl" "aarch64-linux-musl" "x86_64-windows-gnu" ]
        (triple: fetchAsset triple "lxdyn-deps-${triple}.tar.zst")
        // { host-tools = fetchAsset "host-tools" "lxdyn-deps-host-tools-x86_64-linux.tar.zst"; };

      # Deny-list, so a docs or CI edit doesn't rebuild xdyn.
      xdynTestSource = pkgs.lib.cleanSourceWith {
        name = "xdyn-test-source";
        src = self;
        filter = path: _type:
          let rel = pkgs.lib.removePrefix "${self}/" path; in
          !(pkgs.lib.hasPrefix ".github" rel)
          && !(pkgs.lib.hasSuffix ".md" rel);
      };
      # What ships is built from a tree without the tests, so it cannot come to depend on them.
      xdynSource = pkgs.lib.cleanSourceWith {
        name = "xdyn-source";
        src = xdynTestSource;
        filter = path: _type:
          let rel = pkgs.lib.removePrefix "${self}/" path; in
          !(builtins.elem rel [ "test_data" "integration_tests" "validation" ])
          && baseNameOf path != "unit_tests";
      };

      prepareXdyn = ''
        export HOME=$TMPDIR/home ZIG_GLOBAL_CACHE_DIR=$TMPDIR/zig XDG_CACHE_HOME=$TMPDIR/cache
        mkdir -p $HOME $ZIG_GLOBAL_CACHE_DIR $XDG_CACHE_HOME
      '';

      # A flake sees no git tags, so the version comes from build.zig.zon.
      version = builtins.head (builtins.match
        ".*\\.version = \"([^\"]+)\".*" (builtins.readFile ./build.zig.zon));
      # CalVer is YY.M[.P]: build.zig.zon's 26.11.0 is the release 26.11.
      release = let m = builtins.match "([0-9]+\\.[0-9]+)\\.0" version;
        in if m == null then version else builtins.head m;
      revision = self.rev or self.dirtyRev or "unknown";

      # eigen_5 clears a -Werror=uninitialized.
      eigenInclude = "${pkgs.eigen_5}/include/eigen3";

      # What the devShell sets as variables, which a derivation does not see.
      zigFlags = triple: pkgs.lib.concatStringsSep " " [
        "-Ddeps=${fetched.${triple}}"
        "-Ddeps-host=${fetched.host-tools}"
        "-Deigen=${eigenInclude}"
        "-Dcommit=${self.shortRev or self.dirtyShortRev or "unknown"}"
      ];

      # The wheels, the image and the binaries leave Nix, so every store path in them goes, including
      # the closure's build prefix HDF5 bakes in.
      scrubStore = files: "sed -i -E 's|${builtins.storeDir}/[0-9a-z]{32}|${builtins.storeDir}/eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee|g' ${files}";

      # Static binaries: no loader or closure at runtime, so the musl ones run on any Linux and FROM scratch.
      # The binaries lose every symbol; the libraries keep theirs, which linking against them needs.
      mkXdynStatic = triple: let windows = pkgs.lib.hasInfix "-windows-" triple; libs = if windows then "$out/lib/*.lib" else "$out/lib/*.a"; in pkgs.stdenvNoCC.mkDerivation {
        pname = "xdyn-static-${triple}";
        inherit version;
        src = xdynSource;
        nativeBuildInputs = [ pkgs.zig pkgs.llvm ];
        dontFixup = true;
        buildPhase = ''
          runHook preBuild
          ${prepareXdyn}
          zig build -Dtarget=${triple} -Dtests=false ${zigFlags triple} --prefix $out
          runHook postBuild
        '';
        installPhase = "runHook preInstall; runHook postInstall";
        # The PDB is the Windows debug file, which nothing ships.
        postInstall = pkgs.lib.optionalString windows ''
          rm $out/bin/*.pdb
        '' + ''
          llvm-strip --strip-all $out/bin/*
          llvm-strip --strip-debug ${libs}
          ${scrubStore "$out/bin/* ${libs}"}
        '' + pkgs.lib.optionalString (!windows) ''
          for b in $out/bin/*; do
            ! llvm-readelf -l -d $b | grep -qE 'INTERP|NEEDED' || { echo "$b is dynamically linked" >&2; exit 1; }
          done
        '';
      };
      xdynStatic = mkXdynStatic "x86_64-linux-musl";

      # The targets a release ships xdyn for, what runs their binaries on this machine, and the CI
      # runner that tests them where they ship.
      releaseTargets = {
        x86_64-linux-musl = { runner = "ubuntu-latest"; };
        aarch64-linux-musl = { emulator = "qemu"; run = "qemu-aarch64"; tools = [ pkgs.qemu ]; runner = "ubuntu-24.04-arm"; };
        x86_64-windows-gnu = { emulator = "wine"; run = "wine"; tools = [ pkgs.wine64 pkgs.unzip ]; runner = "windows-latest"; };
      };
      # There is one build per platform, so its asset name drops the ABI: x86_64-linux, not x86_64-linux-musl.
      binaryName = triple: "lxdyn-${release}-${pkgs.lib.concatStringsSep "-" (pkgs.lib.take 2 (pkgs.lib.splitString "-" triple))}";
      # What a release attaches per target, for users without Nix or a container: xdyn, its license and notices.
      mkBinaryArchive = triple:
        let
          name = binaryName triple;
          windows = pkgs.lib.hasInfix "-windows-" triple;
        in pkgs.runCommandLocal name { } (''
          mkdir -p $out ${name}
          cp ${mkXdynStatic triple}/bin/xdyn${pkgs.lib.optionalString windows ".exe"} ${name}/
          cp ${./LICENSE.md} ${name}/LICENSE.md
          cp ${./NOTICE.md} ${name}/NOTICE.md
        '' + (if windows then ''
          # Store files are dated 1970, which zip cannot hold: strict_timestamps=False clamps them to 1980.
          ${pkgs.python3}/bin/python3 -c '
          import pathlib, sys, zipfile
          with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED, strict_timestamps=False) as z:
              for f in sorted(pathlib.Path(sys.argv[2]).rglob("*")):
                  z.write(f)
          ' $out/${name}.zip ${name}
        '' else ''
          tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -c ${name} | gzip -9n > $out/${name}.tar.gz
        ''));
      binaryArchives = pkgs.lib.mapAttrs (triple: _: mkBinaryArchive triple) releaseTargets;

      # zig's own clang: one major off, clang-tidy fails on zig's headers and clang-format output drifts.
      zigClang = pkgs.lib.findFirst (p: (p.pname or "") == "clang") (throw "zig has no clang input") pkgs.zig.buildInputs;
      clangTools = pkgs."llvmPackages_${pkgs.lib.versions.major zigClang.version}".clang-tools;
      # Unwrapped: the wrappers put nixpkgs' glibc and libstdc++ headers on CPLUS_INCLUDE_PATH.
      clangPinned = assert clangTools.version == zigClang.version;
        pkgs.runCommandLocal "clang-pinned-${clangTools.version}" { } ''
          mkdir -p $out/bin
          for tool in clang-tidy clang-apply-replacements clangd clang-format; do
            ln -s ${clangTools}/bin/$tool-unwrapped $out/bin/$tool
          done
          ln -s ${clangTools}/bin/run-clang-tidy $out/bin/run-clang-tidy
        '';

      # Selections from one build, so xdyn compiles once for both.
      pickXdyn = { pname, binaries, libraries ? false, description }:
        pkgs.runCommandLocal "${pname}-${version}" {
          inherit version;
          passthru = { inherit release revision; };
          meta.description = description;
        } ''
          mkdir -p $out/bin
          ${pkgs.lib.concatMapStrings (b: "cp ${xdynStatic}/bin/${b} $out/bin/\n") binaries}
          ${pkgs.lib.optionalString libraries "cp -r ${xdynStatic}/lib $out/"}
        '';
      # For consumers such as LOTUSim: the binary, and libxdyn beside it.
      xdyn = pickXdyn {
        pname = "xdyn";
        binaries = [ "xdyn" ];
        libraries = true;
        description = "the xdyn binary and libxdyn, libc++, static x86_64-linux-musl";
      };
      # The deploy image's: the binary alone.
      xdyn-deploy = pickXdyn {
        pname = "xdyn-deploy";
        binaries = [ "xdyn" ];
        description = "the binary the deploy image ships, static x86_64-linux-musl";
      };

      # lastModifiedDate is YYYYMMDDHHMMSS; dockerTools defaults to the epoch.
      commitDate = let d = self.lastModifiedDate; s = start: builtins.substring start; in
        "${s 0 4 d}-${s 4 2 d}-${s 6 2 d}T${s 8 2 d}:${s 10 2 d}:${s 12 2 d}Z";
      # Copied rather than linked from the store, so the image has no /nix and the binaries stay in /usr/bin.
      xdyn-image = pkgs.dockerTools.buildLayeredImage {
        name = "localhost/lxdyn";
        tag = "latest";
        created = commitDate;
        includeStorePaths = false;
        extraCommands = ''
          mkdir -p usr/bin usr/share/doc/lxdyn data
          cp ${xdyn-deploy}/bin/* usr/bin/
          cp ${./LICENSE.md} usr/share/doc/lxdyn/LICENSE.md
          cp ${./NOTICE.md} usr/share/doc/lxdyn/NOTICE.md
        '';
        config = {
          Entrypoint = [ "/usr/bin/xdyn" ];
          # xdyn writes its .h5/.csv/.json next to the cwd
          WorkingDir = "/data";
          Labels = {
            # GHCR links the package to the repository through this one, which is what lets GITHUB_TOKEN push.
            "org.opencontainers.image.source" = "https://github.com/naval-group/lxdyn";
            "org.opencontainers.image.title" = "lxdyn";
            "org.opencontainers.image.description" = "lxdyn, the LOTUSim fork of xdyn: a time-domain ship simulator";
            "org.opencontainers.image.licenses" = "EPL-2.0";
            "org.opencontainers.image.version" = release;
            "org.opencontainers.image.revision" = revision;
          };
        };
      };

      # An importer dlopens the FMU library, so it is a shared object for the importer's libc:
      # glibc on Linux, where xdyn's binaries are static musl.
      mkFmu = { pname, triple, platform, target ? triple }: pkgs.stdenvNoCC.mkDerivation {
        inherit pname;
        inherit version;
        src = xdynSource;
        nativeBuildInputs = [ pkgs.zig pkgs.removeReferencesTo ];
        dontFixup = true;
        buildPhase = ''
          runHook preBuild
          ${prepareXdyn}
          zig build fmu -Dtarget=${target} -Dtests=false ${zigFlags triple} --prefix $TMPDIR/prefix
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          install -Dm755 -t $out/lib $TMPDIR/prefix/fmu/*
          remove-references-to -t ${fetched.${triple}} $out/lib/*
          runHook postInstall
        '';
        meta.description = "xdyn as an FMI 2.0 library, ${platform}";
      };

      # An explicit gnu target takes zig's newest glibc, not build.zig's native 2.28 floor.
      xdyn-fmu-linux64 = mkFmu {
        pname = "xdyn-fmu-linux64"; triple = "x86_64-linux-gnu"; platform = "linux64";
        target = "x86_64-linux-gnu.2.28";
      };

      # The library plus xdyn-make-fmu, which packs a model with it: `xdyn-make-fmu ship.yml -o ship.fmu`.
      # Apart from the library, so a packer or notice edit re-copies files rather than recompiling it.
      xdyn-fmu = pkgs.runCommandLocal "xdyn-fmu-${version}" { nativeBuildInputs = [ pkgs.makeWrapper ]; } ''
        mkdir -p $out
        ln -s ${xdyn-fmu-linux64}/lib $out/lib
        install -Dm644 ${./xdyn_wrapper_fmi/make_fmu.py} $out/share/xdyn-fmu/make_fmu.py
        install -Dm644 ${./LICENSE.md} $out/share/xdyn-fmu/LICENSE.md
        install -Dm644 ${./NOTICE.md} $out/share/xdyn-fmu/NOTICE.md
        makeWrapper ${pkgs.python3}/bin/python3 $out/bin/xdyn-make-fmu \
          --add-flags "$out/share/xdyn-fmu/make_fmu.py --library $out/lib/xdyn_fmu.so"
      '';

      xdyn-fmu-win64 = mkFmu { pname = "xdyn-fmu-win64"; triple = "x86_64-windows-gnu"; platform = "win64"; };

      # The release asset, for importers without Nix: both libraries and the packer.
      xdyn-fmu-zip = pkgs.runCommandLocal "lxdyn-fmu-${version}" { } ''
        dir=lxdyn-fmu-${version}
        mkdir -p $dir/linux64 $dir/win64 $out
        cp ${xdyn-fmu}/lib/xdyn_fmu.so $dir/linux64/
        cp ${xdyn-fmu-win64}/lib/xdyn_fmu.dll $dir/win64/
        cp ${xdyn-fmu}/share/xdyn-fmu/{make_fmu.py,LICENSE.md,NOTICE.md} $dir/
        # Store files are dated 1970, which zip cannot hold: strict_timestamps=False clamps them to 1980.
        ${pkgs.python3}/bin/python3 -c '
        import pathlib, sys, zipfile
        with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED, strict_timestamps=False) as z:
            for f in sorted(pathlib.Path(sys.argv[2]).rglob("*")):
                z.write(f)
        ' $out/$dir.zip $dir
      '';

      # One wheel per CPython upstream still supports. libxdyn compiles once; only the bindings
      # rebuild per interpreter, against its Python.h.
      wheelPythons = [ pkgs.python311 pkgs.python312 pkgs.python313 pkgs.python314 pkgs.python315 ];
      lxdyn-wheels = pkgs.stdenvNoCC.mkDerivation {
        pname = "lxdyn-wheels";
        version = release;
        src = xdynSource;
        # python3 by path only: its setup hook would point every interpreter at its own sysconfig.
        nativeBuildInputs = [ pkgs.zig pkgs.llvm ];
        dontFixup = true;
        buildPhase = ''
          runHook preBuild
          ${prepareXdyn}
          ${pkgs.lib.concatMapStrings (py: ''
            zig build python -Dtarget=x86_64-linux-gnu.2.28 -Dtests=false ${zigFlags "x86_64-linux-gnu"} \
              -Dpython=${py.interpreter} -Dpybind11=${pkgs.python3Packages.pybind11}/include \
              --prefix $TMPDIR/prefix
          '') wheelPythons}
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          # Under its own name: a store path's basename carries the hash.
          cp ${./LICENSE.md} LICENSE.md
          cp ${./NOTICE.md} NOTICE.md
          for so in $TMPDIR/prefix/python/*.so; do
            llvm-strip --strip-debug $so
            ${scrubStore "$so"}
            # manylinux_2_28 is a promise about the symbols the module needs, so it is checked.
            glibc=$(llvm-nm -D --undefined-only $so | grep -oE 'GLIBC_[0-9.]+' | sed 's/^GLIBC_//' | sort -V | tail -1)
            [ "$(printf '%s\n2.28\n' "$glibc" | sort -V | tail -1)" = 2.28 ] \
              || { echo "$so needs GLIBC_$glibc, above manylinux_2_28" >&2; exit 1; }
            ! llvm-readelf -d $so | grep -qiE 'rpath|runpath' || { echo "$so carries an RPATH" >&2; exit 1; }
            ${pkgs.python3.interpreter} xdyn_wrapper_python/make_wheel.py $so --version ${release} --out $out \
              --pyproject xdyn_wrapper_python/pyproject.toml \
              --readme ${./xdyn_wrapper_python/README.md} --license LICENSE.md --license NOTICE.md
          done
          [ "$(ls $out/*.whl | wc -l)" = ${toString (builtins.length wheelPythons)} ]
          runHook postInstall
        '';
        meta.description = "the lxdyn Python wheels, one per CPython, manylinux_2_28 x86_64";
      };

      # A release archive as a user gets it: unpacked, asked its version, and run on a tutorial.
      # Its output is the archive, so what gets uploaded is what ran.
      mkBinaryCheck = triple: { tools ? [ ], run ? "", ... }:
        pkgs.runCommandLocal "xdyn-binary-${triple}" { nativeBuildInputs = tools; } ''
          export HOME=$TMPDIR WINEPREFIX=$TMPDIR/wine WINEDEBUG=-all
          for a in ${binaryArchives.${triple}}/*; do
            case $a in *.zip) unzip -q $a ;; *) tar -xzf $a ;; esac
          done
          cd ${binaryName triple}
          ${run} ./xdyn* --version | grep -q "^xdyn ${release} "
          cp ${./test_data/tutorials/tutorial_01_falling_ball.yml} ball.yml
          ${run} ./xdyn* ball.yml --dt 0.1 --tend 1 -o out.csv
          [ "$(wc -l < out.csv)" -gt 1 ]
          mkdir $out && cp ${binaryArchives.${triple}}/* $out/
        '';

      # Hermetic unit suites from a cold cache: what CI trusts, too slow for the edit-test loop.
      mkUnitCheck = { name ? "xdyn-unit-${triple}", triple, tools ? [ ], test }:
        pkgs.stdenvNoCC.mkDerivation {
          inherit name;
          src = xdynTestSource;
          nativeBuildInputs = [ pkgs.zig ] ++ tools;
          dontFixup = true;
          buildPhase = ''
            runHook preBuild
            ${prepareXdyn}
            export WINEPREFIX=$TMPDIR/wine WINEDEBUG=-all
            ${test}
            runHook postBuild
          '';
          installPhase = "touch $out";
        };

      checks = {
        # The suite wants /lib64/ld-linux-x86-64.so.2, which the sandbox lacks: run it via nixpkgs' loader.
        unit-x86_64-linux-gnu = mkUnitCheck {
          triple = "x86_64-linux-gnu";
          test = ''
            zig build ${zigFlags "x86_64-linux-gnu"} --prefix $TMPDIR/prefix
            mkdir $TMPDIR/scratch && cd $TMPDIR/scratch
            for suite in run_all_tests run_cli_tests run_ssc_tests; do
              ${pkgs.glibc}/lib/ld-linux-x86-64.so.2 --library-path ${pkgs.glibc}/lib \
                $TMPDIR/prefix/bin/$suite
            done
          '';
        };
        # The pybind11 wrapper is linted too, so the database needs a Python's headers.
        tidy = mkUnitCheck {
          name = "xdyn-tidy";
          triple = "x86_64-linux-gnu";
          tools = [ clangPinned ];
          test = ''
            zig build tidy ${zigFlags "x86_64-linux-gnu"} \
              -Dpython=${pkgs.python3.interpreter} -Dpybind11=${pkgs.python3Packages.pybind11}/include
            sh tools/tidy/run.sh
          '';
        };
        # Packs a model with the installed xdyn-make-fmu, as a user would.
        fmu-x86_64-linux-gnu = pkgs.runCommandLocal "xdyn-fmu-smoke" { } ''
          ${xdyn-fmu}/bin/xdyn-make-fmu ${xdynTestSource}/xdyn_wrapper_fmi/unit_tests/propelled_ship.yml -o ship.fmu
          ${pkgs.python3}/bin/python3 -m zipfile -l ship.fmu > ship.list
          grep -q modelDescription.xml ship.list
          grep -q binaries/linux64/xdyn_fmu.so ship.list
          grep -q documentation/licenses/NOTICE.md ship.list
          touch $out
        '';
        lint = pkgs.runCommandLocal "xdyn-lint" { src = xdynTestSource; nativeBuildInputs = [ pkgs.zig clangPinned ]; } ''
          cp -r $src/. . && sh tools/lint.sh && touch $out
        '';
      };

      # A target's unit suites, built here for its CI runner, which points XDYN_TEST_DATA_DIR at a
      # checkout's test_data/.
      mkTestRunners = triple: pkgs.stdenvNoCC.mkDerivation {
        name = "xdyn-test-runners-${triple}";
        src = xdynTestSource;
        nativeBuildInputs = [ pkgs.zig pkgs.llvm ];
        dontFixup = true;
        buildPhase = ''
          runHook preBuild
          ${prepareXdyn}
          zig build install -Dtarget=${triple} ${zigFlags triple} --prefix $TMPDIR/prefix
          runHook postBuild
        '';
        installPhase = ''
          mkdir -p $out/bin
          cp $TMPDIR/prefix/bin/run_* $out/bin/
          # The PDB is the Windows debug file, which the runner has no use for.
          rm -f $out/bin/*.pdb
          # The symbols stay for a readable crash; the DWARF goes, 256 MB to 39 MB for run_all_tests.
          llvm-strip --strip-debug $out/bin/*
        '';
      };
      testRunners = pkgs.lib.mapAttrs (triple: _: mkTestRunners triple) releaseTargets;

      # Every release target on this machine: its archive run as a user would, and the unit suites of those
      # that need an emulator. Local only: CI tests each target on its own runner.
      crossChecks =
        pkgs.lib.mapAttrs' (triple: t: pkgs.lib.nameValuePair "binary-${triple}" (mkBinaryCheck triple t)) releaseTargets
        // pkgs.lib.concatMapAttrs (triple: t: pkgs.lib.optionalAttrs (t ? emulator) {
          # -fqemu/-fwine, or the host's binfmt_misc would run the suite without either.
          "unit-${triple}" = mkUnitCheck {
            inherit triple;
            inherit (t) tools;
            test = "zig build test -Dtarget=${triple} -f${t.emulator} ${zigFlags triple}";
          };
        }) releaseTargets;
    in {
      packages.${system} = closures // { inherit xdyn xdyn-deploy xdyn-image xdyn-fmu xdyn-fmu-win64 xdyn-fmu-zip lxdyn-wheels; }
        // pkgs.lib.mapAttrs' (triple: drv: pkgs.lib.nameValuePair "lxdyn-binary-${triple}" drv) binaryArchives
        // pkgs.lib.mapAttrs' (triple: drv: pkgs.lib.nameValuePair "deps-${triple}" drv) fetched
        // pkgs.lib.mapAttrs' (triple: drv: pkgs.lib.nameValuePair "test-runners-${triple}" drv) testRunners
        # `nix build .#cross-checks` builds them all, `.#cross-checks.<name>` one.
        // { cross-checks = pkgs.linkFarmFromDrvs "cross-checks" (builtins.attrValues crossChecks) // crossChecks; };
      # The native target only, so a local run stays one build however many targets a release ships.
      checks.${system} = checks;
      # The jobs CI runs, one per name.
      legacyPackages.${system}.ci = {
        # The FMU's check runs in fmu-build, beside the library it packs.
        checks = builtins.filter (n: !(pkgs.lib.hasPrefix "fmu-" n)) (builtins.attrNames checks);
        targets = pkgs.lib.mapAttrsToList (triple: t: { inherit triple; inherit (t) runner; }) releaseTargets;
        release-targets = builtins.attrNames releaseTargets;
        inherit release;
        # For the runners without Nix: the uv this shell pins.
        uv = pkgs.uv.version;
      };

      # ⛔ No nixpkgs C++ library: pkgs.boost/grpc/hdf5/yaml-cpp/gtest are libstdc++ builds, the ABI
      # wall. xdyn's own closures reach zig build by path only, never on a compiler search path.
      # No pkgs.binutils: its wrapped ld breaks uv's host cc. See decisions.md.
      devShells.${system} = let
        # mkShellNoCC: mkShell's cc-wrapper exports CPATH, which zig cc honours.
        toolsShell = pkgs.mkShellNoCC {
          packages = [
            pkgs.zig
            pkgs.mise
            pkgs.git            # the release tasks read the tag with git describe
            pkgs.uv             # owns the interpreters: a nixpkgs python leaks PYTHONPATH
            pkgs.gdb
            pkgs.llvm           # llvm-nm/llvm-strip read every target, unlike binutils
            pkgs.zstd
            clangPinned         # clang-tidy, clang-format and clangd, at zig's clang version
            pkgs.skopeo         # publishes the image from its archive: no daemon, no local store
          ];
          # mise.toml requires it: every task runs on these tools, never the host's.
          LXDYN_DEVSHELL = "1";
          XDYN_EIGEN = eigenInclude;
          # Headers only, like Eigen: a path, so none of the package's Python lands in the shell.
          XDYN_PYBIND11 = "${pkgs.python3Packages.pybind11}/include";
          # The interpreter the tidy check passes, so `mise run tidy` reads the same Python headers.
          XDYN_PYTHON = pkgs.python3.interpreter;
          shellHook = ''
            echo "xdyn devShell: $(zig version), $(uv --version)"
          '';
        };

        # qemu and wine only run the cross suites; wine alone is bigger than everything above.
        withRunners = shell: shell.overrideAttrs (old: {
          nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.qemu pkgs.wine64 ];
          shellHook = old.shellHook + ''
            echo "  cross runners: $(qemu-aarch64 --version | head -1), $(wine --version)"
          '';
        });

        # build.zig and pack.sh read $XDYN_CLOSURES/<triple> and $XDYN_CLOSURES/host-tools.
        withClosures = { host, closure, triples }: shell: shell.overrideAttrs (old: {
          XDYN_CLOSURES = pkgs.linkFarm "xdyn-closures" (pkgs.lib.genAttrs triples closure // { host-tools = host; });
          shellHook = old.shellHook + ''
            echo "  closures: ${pkgs.lib.concatStringsSep ", " triples}"
          '';
        });

        native = [ "x86_64-linux-gnu" ];
        crossTriples = [ "x86_64-linux-gnu" "x86_64-linux-musl" "aarch64-linux-musl" "x86_64-windows-gnu" ];
        published = triples: withClosures { host = fetched.host-tools; closure = t: fetched.${t}; inherit triples; };
        # From this commit's recipes and pins, to prepare a closure set before it is published.
        fromRecipes = triples: withClosures { host = hostTools; closure = t: closures."libcxx-deps-${t}"; inherit triples; };
      in {
        default = published native toolsShell;
        cross = published crossTriples (withRunners toolsShell);
        built = fromRecipes native toolsShell;
        built-cross = fromRecipes crossTriples (withRunners toolsShell);

        # cmake, ninja and nasm exist only to build a closure on the host, so no closure is set.
        # gRPC turns BoringSSL's assembly off under Ninja when it finds no nasm, on every target,
        # though only Windows' is NASM syntax.
        deps = (withRunners toolsShell).overrideAttrs (old: {
          # curl: fetch-sources.sh downloads Boost. .bin, so none of curl's headers or libraries reach the shell.
          nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.cmake pkgs.ninja pkgs.nasm pkgs.curl.bin ];
          shellHook = old.shellHook + ''
            echo "  closure toolchain: $(cmake --version | head -1), ninja $(ninja --version)"
          '';
        });
      };
    };
}
