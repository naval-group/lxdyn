# The dependency closures xdyn builds against: the published ones, and the same built from these
# recipes, which a closure tag packs and publishes.
{ pkgs, inputs, triples, zigBuild }:
let
  # The published ones, by the tag and hashes in assets.sha256.
  assetLines = pkgs.lib.splitString "\n" (builtins.readFile ./assets.sha256);
  assetTag = pkgs.lib.removePrefix "# tag: " (pkgs.lib.findFirst (pkgs.lib.hasPrefix "# tag: ")
    (throw "deps/assets.sha256 has no '# tag:' line") assetLines);

  fetchAsset = flavor: asset:
    let
      line = pkgs.lib.findFirst (pkgs.lib.hasSuffix "  ${asset}")
        (throw "deps/assets.sha256 has no entry for ${asset}") assetLines;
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

  fetched = pkgs.lib.genAttrs triples (triple: fetchAsset triple "lxdyn-deps-${triple}.tar.zst")
    // { host-tools = fetchAsset "host-tools" "lxdyn-deps-host-tools-x86_64-linux.tar.zst"; };

  # One closure per target and the host tools, in the layout build.zig and pack.sh read $XDYN_CLOSURES in.
  closuresFor = { host, closure, triples }:
    pkgs.linkFarm "xdyn-closures" (pkgs.lib.genAttrs triples closure // { host-tools = host; });
  publishedClosures = triples: closuresFor { host = fetched.host-tools; closure = t: fetched.${t}; inherit triples; };
  # From this commit's recipes and pins, to prepare a closure set before it is published.
  builtClosures = triples: closuresFor { host = hostTools; closure = t: closures."libcxx-deps-${t}"; inherit triples; };

  # Closures wrap these recipes rather than reimplement them. stdenvNoCC keeps every compiler but
  # zig out; src is the recipes alone, so no xdyn edit, new asset hash or README edit invalidates them.
  depsRecipes = pkgs.lib.fileset.toSource {
    root = ./.;
    fileset = pkgs.lib.fileset.difference ./. (pkgs.lib.fileset.unions [
      ./assets.sha256 ./pack.sh ./closures.nix ./README.md
    ]);
  };
  closureTools = [ pkgs.cmake pkgs.ninja pkgs.nasm pkgs.git pkgs.llvm ];
  # What copy-sources.sh copies into the recipes' $SRC.
  closureSources = { XDYN_SRC_HDF5 = inputs.src-hdf5; XDYN_SRC_GRPC = inputs.src-grpc; };

  # Static protoc and grpc_cpp_plugin: a closure's own are dynamic, which a sandbox can't run.
  # Built here to build the closures, to be packed, and for `.#built`; xdyn builds with the fetched asset.
  hostTools = zigBuild {
    name = "lxdyn-deps-host-tools";
    src = depsRecipes;
    env = closureSources;
    tools = closureTools;
    build = ''
      export XDYN_DEPS_SRC=$TMPDIR/src XDYN_DEPS=$out XDYN_DEPS_HOST=$out
      sh ./copy-sources.sh
      sh ./build-host-tools.sh
    '';
    meta.description = "protoc and grpc_cpp_plugin for the build machine, static";
  };

  mkClosure = triple: zigBuild {
    name = "libcxx-deps-${triple}";
    src = depsRecipes;
    env = closureSources;
    tools = closureTools;
    build = ''
      export XDYN_DEPS_SRC=$TMPDIR/src XDYN_DEPS=$out XDYN_DEPS_HOST=${hostTools}
      sh ./build-all.sh ${triple}
    '';
    meta.description = "xdyn C++ dependency closure, libc++, ${triple}";
  };

  closures = { host-tools = hostTools; }
    // pkgs.lib.listToAttrs (map (triple: pkgs.lib.nameValuePair "libcxx-deps-${triple}" (mkClosure triple)) triples);
in {
  inherit fetched publishedClosures builtClosures closureSources hostTools closures;
}
