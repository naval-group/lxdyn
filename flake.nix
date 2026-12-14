{
  description = "xdyn — zig/libc++ development shell";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

    # The trees build.zig reads, Boost's headers and the yaml-cpp and googletest it compiles, then the
    # closure sources. `refs/tags/` is spelled out because a bare ref resolves as a branch.
    src-boost      = { url = "tarball+https://github.com/boostorg/boost/releases/download/boost-1.92.0/boost-1.92.0-b2-nodocs.tar.xz"; flake = false; };
    src-yaml-cpp   = { url = "github:jbeder/yaml-cpp/yaml-cpp-0.9.0"; flake = false; };
    src-googletest = { url = "github:google/googletest/v1.18.0";      flake = false; };
    src-hdf5       = { url = "github:HDFGroup/hdf5/2.3.0";            flake = false; };
    src-grpc       = { url = "git+https://github.com/grpc/grpc?ref=refs/tags/v1.86.0&submodules=1"; flake = false; };
  };

  outputs = { self, nixpkgs, ... }@inputs:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };

      # The targets a release ships xdyn for, what runs their binaries on this machine, and the CI
      # runner that tests them where they ship.
      releaseTargets = {
        x86_64-linux-musl = { runner = "ubuntu-latest"; };
        aarch64-linux-musl = { emulator = "qemu"; run = "qemu-aarch64"; tools = [ pkgs.qemu ]; runner = "ubuntu-24.04-arm"; };
        x86_64-windows-gnu = { emulator = "wine"; run = "wine"; tools = [ pkgs.wine64 pkgs.unzip ]; runner = "windows-latest"; };
      };
      # The targets a closure is published for: the release targets, and gnu for the native build,
      # the wheels and the Linux FMU.
      triples = [ "x86_64-linux-gnu" "x86_64-linux-musl" "aarch64-linux-musl" "x86_64-windows-gnu" ];

      # A flake sees no git tags, so the version comes from build.zig.zon.
      version = builtins.head (builtins.match
        ".*\\.version = \"([^\"]+)\".*" (builtins.readFile ./build.zig.zon));
      # CalVer is YY.M[.P]: build.zig.zon's 26.11.0 is the release 26.11.
      release = let m = builtins.match "([0-9]+\\.[0-9]+)\\.0" version;
        in if m == null then version else builtins.head m;
      revision = self.rev or self.dirtyRev or "unknown";

      # lastModifiedDate is YYYYMMDDHHMMSS; dockerTools defaults to the epoch.
      commitDate = let d = self.lastModifiedDate; s = start: builtins.substring start; in
        "${s 0 4 d}-${s 4 2 d}-${s 6 2 d}T${s 8 2 d}:${s 10 2 d}:${s 12 2 d}Z";

      # The published closures, and the same built from deps/'s recipes for a closure tag.
      deps = import ./deps/closures.nix { inherit pkgs inputs triples zigBuild; };
      inherit (deps) fetched publishedClosures builtClosures closureSources hostTools closures;

      # The trees build.zig reads, by the variables it reads them from: the devShell sets them, and so
      # does every derivation that runs it. Each is a path, so a bump of any needs no closure.
      pinnedTrees = {
        # eigen_5 clears a -Werror=uninitialized.
        XDYN_EIGEN = "${pkgs.eigen_5}/include/eigen3";
        XDYN_BOOST = inputs.src-boost;
        XDYN_YAML_CPP = inputs.src-yaml-cpp;
        XDYN_GOOGLETEST = inputs.src-googletest;
      };
      # The Python module's, which tidy lints too: pybind11's headers, and the interpreter they build for.
      pythonTrees = {
        XDYN_PYBIND11 = "${pkgs.python3Packages.pybind11}/include";
        XDYN_PYTHON = pkgs.python3.interpreter;
      };
      commitFlag = "-Dcommit=${self.shortRev or self.dirtyShortRev or "unknown"}";

      # Deny-list, so a docs, CI or Nix edit doesn't rebuild xdyn: the build reads the flake's trees
      # through the environment, never its files.
      xdynTestSource = pkgs.lib.cleanSourceWith {
        name = "xdyn-test-source";
        src = self;
        filter = path: _type:
          let rel = pkgs.lib.removePrefix "${self}/" path; in
          !(pkgs.lib.hasPrefix ".github" rel)
          && !(pkgs.lib.hasSuffix ".md" rel)
          && !(pkgs.lib.hasSuffix ".nix" rel)
          && rel != "flake.lock";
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

      # Every derivation that runs zig. A sandbox has no writable HOME or zig cache, and fixup's
      # binutils strip silently skips foreign-target files.
      zigBuild = { name, src, triple ? null, env ? { }, tools ? [ ], build, install ? "", meta ? { } }: pkgs.stdenvNoCC.mkDerivation ({
        inherit name src meta;
        nativeBuildInputs = [ pkgs.zig ] ++ tools;
        dontFixup = true;
        buildPhase = ''
          export HOME=$TMPDIR/home ZIG_GLOBAL_CACHE_DIR=$TMPDIR/zig XDG_CACHE_HOME=$TMPDIR/cache
          mkdir -p $HOME $ZIG_GLOBAL_CACHE_DIR $XDG_CACHE_HOME
          ${build}
        '';
        installPhase = install;
        dontInstall = install == "";
      } // pkgs.lib.optionalAttrs (triple != null) (pinnedTrees // { XDYN_CLOSURES = publishedClosures [ triple ]; }) // env);

      # Store files are dated 1970, which zip cannot hold: strict_timestamps=False clamps them to 1980.
      zipDir = zip: dir: ''
        ${pkgs.python3}/bin/python3 -c '
        import pathlib, sys, zipfile
        with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED, strict_timestamps=False) as z:
            for f in sorted(pathlib.Path(sys.argv[2]).rglob("*")):
                z.write(f)
        ' ${zip} ${dir}
      '';

      # The wheels, the image and the binaries leave Nix, so every store path in them goes, including
      # the closure's build prefix HDF5 bakes in.
      scrubStore = files: "sed -i -E 's|${builtins.storeDir}/[0-9a-z]{32}|${builtins.storeDir}/eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee|g' ${files}";

      # The licenses of every library compiled into a release artifact, one file shipped in each.
      thirdPartyLicenses = let
        lock = (builtins.fromJSON (builtins.readFile ./flake.lock)).nodes;
        pinned = input: let o = lock.${input}.original; in
          if o.type == "github" then "https://github.com/${o.owner}/${o.repo}/tree/${o.ref}"
          else if o ? ref then "${o.url}/tree/${pkgs.lib.removePrefix "refs/tags/" o.ref}"
          else o.url;
        fromNixpkgs = p: "${p.meta.homepage}, ${p.version}";
        grpc = inputs.src-grpc;
        inGrpc = dir: "`${dir}` in ${pinned "src-grpc"}";
        zigLibc = "${pkgs.zig}/lib/zig/libc";
        libraries = [
          { name = "gRPC"; license = "Apache-2.0"; source = pinned "src-grpc"; files = [ "${grpc}/LICENSE" "${grpc}/NOTICE.txt" ]; }
          { name = "address_sorting"; license = "Apache-2.0"; source = inGrpc "third_party/address_sorting"; files = [ "${grpc}/third_party/address_sorting/LICENSE" ]; }
          { name = "Abseil"; license = "Apache-2.0"; source = inGrpc "third_party/abseil-cpp"; files = [ "${grpc}/third_party/abseil-cpp/LICENSE" ]; }
          { name = "BoringSSL"; license = "Apache-2.0"; source = inGrpc "third_party/boringssl-with-bazel"; files = [ "${grpc}/third_party/boringssl-with-bazel/LICENSE" ]; }
          { name = "Protocol Buffers, with upb"; license = "BSD-3-Clause"; source = inGrpc "third_party/protobuf"; files = [ "${grpc}/third_party/protobuf/LICENSE" ]; }
          { name = "utf8_range"; license = "MIT"; source = inGrpc "third_party/utf8_range"; files = [ "${grpc}/third_party/utf8_range/LICENSE" ]; }
          { name = "RE2"; license = "BSD-3-Clause"; source = inGrpc "third_party/re2"; files = [ "${grpc}/third_party/re2/LICENSE" ]; }
          { name = "c-ares"; license = "MIT"; source = inGrpc "third_party/cares/cares"; files = [ "${grpc}/third_party/cares/cares/LICENSE.md" ]; }
          { name = "xxHash"; license = "BSD-2-Clause"; source = inGrpc "third_party/xxhash"; files = [ "${grpc}/third_party/xxhash/LICENSE" ]; }
          { name = "zlib"; license = "Zlib"; source = inGrpc "third_party/zlib"; files = [ "${grpc}/third_party/zlib/LICENSE" ]; }
          { name = "HDF5"; license = "BSD-3-Clause"; source = pinned "src-hdf5"; files = [ "${inputs.src-hdf5}/LICENSE" ]; }
          { name = "Boost"; license = "BSL-1.0"; source = pinned "src-boost"; files = [ "${inputs.src-boost}/LICENSE_1_0.txt" ]; }
          { name = "yaml-cpp"; license = "MIT"; source = pinned "src-yaml-cpp"; files = [ "${inputs.src-yaml-cpp}/LICENSE" ]; }
          { name = "Eigen"; license = "MPL-2.0"; source = fromNixpkgs pkgs.eigen_5; files = [ "${pkgs.eigen_5.src}/COPYING.MPL2" ]; }
          { name = "RapidJSON"; license = "MIT"; source = "https://github.com/Tencent/rapidjson"; files = [ ./external/rapidjson/license.txt ]; }
          { name = "stb"; license = "MIT OR Unlicense"; source = "https://github.com/nothings/stb"; files = [ ./external/stb/LICENSE ]; }
          { name = "WebSocket++"; license = "BSD-3-Clause"; source = "https://github.com/LocutusOfBorg/websocketpp"; files = [ ./external/websocketpp/COPYING ]; }
          { name = "base91x"; license = "Zlib"; source = "https://github.com/r-lyeh/base91x"; files = [ ./external/thirdparty/base91x/LICENSE ]; }
          { name = "eigen3-hdf5"; license = "MIT"; source = "https://github.com/garrison/eigen3-hdf5"; files = [ ./external/thirdparty/eigen3-hdf5/LICENSE ]; }
          { name = "FMI 2 headers"; license = "BSD-2-Clause"; only = "the FMU"; source = "https://github.com/modelica/fmi-standard"; files = [ ./external/fmi2/LICENSE.txt ]; }
          { name = "pybind11"; license = "BSD-3-Clause"; only = "the lxdyn wheels"; source = fromNixpkgs pkgs.python3Packages.pybind11; files = [ "${pkgs.python3Packages.pybind11.src}/LICENSE" ]; }
          { name = "Zig's compiler_rt"; license = "MIT"; source = fromNixpkgs pkgs.zig; files = [ "${pkgs.zig.src}/LICENSE" ]; }
          { name = "musl"; license = "MIT"; only = "the Linux binaries and the image"; source = "https://musl.libc.org, through zig ${pkgs.zig.version}"; files = [ "${zigLibc}/musl/COPYRIGHT" ]; }
          { name = "mingw-w64"; license = "ZPL-2.1"; only = "the Windows binary and FMU"; source = "https://www.mingw-w64.org, through zig ${pkgs.zig.version}"; files = [ "${zigLibc}/mingw/COPYING" ]; }
        ];
        section = l: ''
          { printf '\n## %s\n\n%s, from %s.%s\n' ${pkgs.lib.escapeShellArgs [ l.name l.license l.source (if l ? only then " In ${l.only} only." else "") ]}
            for f in ${pkgs.lib.concatMapStringsSep " " (f: "${f}") l.files}; do printf '\n```text\n'; sed -e '$a\' $f; printf '```\n'; done
          } >> $out
        '';
      in pkgs.runCommandLocal "THIRD-PARTY-LICENSES.md" { } ''
        printf '# Third-party licenses\n\nThe libraries compiled into lxdyn'"'"'s release artifacts, and their licenses.\n' > $out
        ${pkgs.lib.concatMapStrings section libraries}
      '';

      # Static binaries: no loader or closure at runtime, so the musl ones run on any Linux and FROM scratch.
      # The binaries lose every symbol; the libraries keep theirs, which linking against them needs.
      mkXdynStatic = triple: let windows = pkgs.lib.hasInfix "-windows-" triple; libs = if windows then "$out/lib/*.lib" else "$out/lib/*.a"; in zigBuild {
        name = "xdyn-static-${triple}-${version}";
        inherit triple;
        src = xdynSource;
        tools = [ pkgs.llvm ];
        build = "zig build -Dtarget=${triple} -Dtests=false ${commitFlag} --prefix $out";
        # The PDB is the Windows debug file, which nothing ships.
        install = pkgs.lib.optionalString windows ''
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
        meta.description = "the xdyn binary and libxdyn, static ${triple}";
      };
      # For consumers such as LOTUSim, and the image: the binary, and libxdyn beside it.
      xdyn = mkXdynStatic "x86_64-linux-musl";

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
          cp ${thirdPartyLicenses} ${name}/THIRD-PARTY-LICENSES.md
        '' + (if windows then zipDir "$out/${name}.zip" name else ''
          tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -c ${name} | gzip -9n > $out/${name}.tar.gz
        ''));
      binaryArchives = pkgs.lib.mapAttrs (triple: _: mkBinaryArchive triple) releaseTargets;

      # Copied rather than linked from the store, so the image has no /nix and the binaries stay in /usr/bin.
      xdyn-image = pkgs.dockerTools.buildLayeredImage {
        name = "localhost/lxdyn";
        tag = "latest";
        created = commitDate;
        includeStorePaths = false;
        extraCommands = ''
          mkdir -p usr/bin usr/share/doc/lxdyn data
          cp ${xdyn}/bin/* usr/bin/
          cp ${./LICENSE.md} usr/share/doc/lxdyn/LICENSE.md
          cp ${./NOTICE.md} usr/share/doc/lxdyn/NOTICE.md
          cp ${thirdPartyLicenses} usr/share/doc/lxdyn/THIRD-PARTY-LICENSES.md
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
      mkFmu = { pname, triple, platform, target ? triple }: zigBuild {
        name = "${pname}-${version}";
        inherit triple;
        src = xdynSource;
        tools = [ pkgs.removeReferencesTo ];
        build = "zig build fmu -Dtarget=${target} -Dtests=false ${commitFlag} --prefix $TMPDIR/prefix";
        install = ''
          install -Dm755 -t $out/lib $TMPDIR/prefix/fmu/*
          remove-references-to -t $XDYN_CLOSURES $out/lib/*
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
        install -Dm644 ${thirdPartyLicenses} $out/share/xdyn-fmu/THIRD-PARTY-LICENSES.md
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
        cp ${xdyn-fmu}/share/xdyn-fmu/{make_fmu.py,LICENSE.md,NOTICE.md,THIRD-PARTY-LICENSES.md} $dir/
        ${zipDir "$out/$dir.zip" "$dir"}
      '';

      # One wheel per CPython upstream still supports. libxdyn compiles once; only the bindings
      # rebuild per interpreter, against its Python.h.
      wheelPythons = [ pkgs.python311 pkgs.python312 pkgs.python313 pkgs.python314 pkgs.python315 ];
      lxdyn-wheels = zigBuild {
        name = "lxdyn-wheels-${release}";
        triple = "x86_64-linux-gnu";
        env = pythonTrees;
        src = xdynSource;
        # python3 by path only: its setup hook would point every interpreter at its own sysconfig.
        tools = [ pkgs.llvm ];
        build = pkgs.lib.concatMapStrings (py: ''
          XDYN_PYTHON=${py.interpreter} zig build python -Dtarget=x86_64-linux-gnu.2.28 -Dtests=false ${commitFlag} \
            --prefix $TMPDIR/prefix
        '') wheelPythons;
        install = ''
          # Under its own name: a store path's basename carries the hash.
          cp ${./LICENSE.md} LICENSE.md
          cp ${./NOTICE.md} NOTICE.md
          cp ${thirdPartyLicenses} THIRD-PARTY-LICENSES.md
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
              --readme ${./xdyn_wrapper_python/README.md} --license LICENSE.md --license NOTICE.md --license THIRD-PARTY-LICENSES.md
          done
          [ "$(ls $out/*.whl | wc -l)" = ${toString (builtins.length wheelPythons)} ]
        '';
        meta.description = "the lxdyn Python wheels, one per CPython, manylinux_2_28 x86_64";
      };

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

      # Hermetic unit suites from a cold cache: what CI trusts, too slow for the edit-test loop.
      mkUnitCheck = { name ? "xdyn-unit-${triple}", triple, env ? { }, tools ? [ ], test }: zigBuild {
        inherit name triple env tools;
        src = xdynTestSource;
        build = test;
        install = "touch $out";
      };

      checks = {
        # The suite wants /lib64/ld-linux-x86-64.so.2, which the sandbox lacks: run it via nixpkgs' loader.
        unit-x86_64-linux-gnu = mkUnitCheck {
          triple = "x86_64-linux-gnu";
          test = ''
            zig build ${commitFlag} --prefix $TMPDIR/prefix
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
          env = pythonTrees;
          tools = [ clangPinned ];
          test = ''
            zig build tidy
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
          grep -q documentation/licenses/THIRD-PARTY-LICENSES.md ship.list
          touch $out
        '';
        lint = pkgs.runCommandLocal "xdyn-lint" { src = xdynTestSource; nativeBuildInputs = [ pkgs.zig clangPinned pkgs.python3 ]; } ''
          cp -r $src/. . && python3 tools/lint.py && touch $out
        '';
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

      # Every release target on this machine: its archive run as a user would, and the unit suites of those
      # that need an emulator. Local only: CI tests each target on its own runner.
      crossChecks =
        pkgs.lib.mapAttrs' (triple: t: pkgs.lib.nameValuePair "binary-${triple}" (mkBinaryCheck triple t)) releaseTargets
        // pkgs.lib.concatMapAttrs (triple: t: pkgs.lib.optionalAttrs (t ? emulator) {
          # -fqemu/-fwine, or the host's binfmt_misc would run the suite without either.
          "unit-${triple}" = mkUnitCheck {
            inherit triple;
            inherit (t) tools;
            test = "WINEPREFIX=$TMPDIR/wine WINEDEBUG=-all zig build test -Dtarget=${triple} -f${t.emulator} ${commitFlag}";
          };
        }) releaseTargets;

      # A target's unit suites, built here for its CI runner, which points XDYN_TEST_DATA_DIR at a
      # checkout's test_data/.
      mkTestRunners = triple: zigBuild {
        name = "xdyn-test-runners-${triple}";
        inherit triple;
        src = xdynTestSource;
        tools = [ pkgs.llvm ];
        build = "zig build install -Dtarget=${triple} ${commitFlag} --prefix $TMPDIR/prefix";
        install = ''
          mkdir -p $out/bin
          cp $TMPDIR/prefix/bin/run_* $out/bin/
          # The PDB is the Windows debug file, which the runner has no use for.
          rm -f $out/bin/*.pdb
          # The symbols stay for a readable crash; the DWARF goes, 256 MB to 39 MB for run_all_tests.
          llvm-strip --strip-debug $out/bin/*
        '';
      };
      testRunners = pkgs.lib.mapAttrs (triple: _: mkTestRunners triple) releaseTargets;

    in {
      packages.${system} = closures // { inherit xdyn xdyn-image xdyn-fmu xdyn-fmu-win64 xdyn-fmu-zip lxdyn-wheels; }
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
        toolsShell = pkgs.mkShellNoCC ({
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
          shellHook = ''
            echo "xdyn devShell: $(zig version), $(uv --version)"
          '';
        } // pinnedTrees // pythonTrees);

        # qemu and wine only run the cross suites; wine alone is bigger than everything above.
        withRunners = shell: shell.overrideAttrs (old: {
          nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.qemu pkgs.wine64 ];
          shellHook = old.shellHook + ''
            echo "  cross runners: $(qemu-aarch64 --version | head -1), $(wine --version)"
          '';
        });

        withClosures = farm: triples: shell: shell.overrideAttrs (old: {
          XDYN_CLOSURES = farm;
          shellHook = old.shellHook + ''
            echo "  closures: ${pkgs.lib.concatStringsSep ", " triples}"
          '';
        });

        native = [ "x86_64-linux-gnu" ];
        published = triples: withClosures (publishedClosures triples) triples;
        fromRecipes = triples: withClosures (builtClosures triples) triples;
      in {
        default = published native toolsShell;
        cross = published triples (withRunners toolsShell);
        built = fromRecipes native toolsShell;
        built-cross = fromRecipes triples (withRunners toolsShell);

        # cmake, ninja and nasm exist only to build a closure on the host, so no closure is set.
        # gRPC turns BoringSSL's assembly off under Ninja when it finds no nasm, on every target,
        # though only Windows' is NASM syntax.
        deps = toolsShell.overrideAttrs (old: {
          nativeBuildInputs = old.nativeBuildInputs ++ [ pkgs.cmake pkgs.ninja pkgs.nasm ];
          shellHook = old.shellHook + ''
            echo "  closure toolchain: $(cmake --version | head -1), ninja $(ninja --version)"
          '';
        } // closureSources);
      };
    };
}
