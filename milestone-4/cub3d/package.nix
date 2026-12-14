{
  inputs,
  lib,
  ...
}: let
  version = lib.trim (builtins.readFile ./version.txt);
  meta = {
    description = "Wolfenstein 3D clone";
    maintainers = [lib.maintainers.airone01];
    license = lib.licenses.mit;
  };
in {
  perSystem = {
    config,
    pkgs,
    system,
    ...
  }: {
    packages = {
      # Installs cub3d and cub3d_bonus, plus the maps and textures in
      # share/cub3d. Run e.g. `cub3d_bonus $out/share/cub3d/maps/games/<map>.cub`
      cub3d = pkgs.stdenv.mkDerivation {
        pname = "cub3d";
        inherit version meta;

        # This project plus the shared CMake helpers it includes
        src = lib.fileset.toSource {
          root = ../..;
          fileset = lib.fileset.unions [./. ../../cmake];
        };
        cmakeDir = "../milestone-4/cub3d";

        nativeBuildInputs = [pkgs.cmake];
        buildInputs = [
          config.packages.libft
          config.packages.ft_printf
          config.packages.get_next_line
          config.packages.minilibx
          pkgs.libx11
          pkgs.libxext
          pkgs.xorgproto
        ];

        postInstall = ''
          mkdir -p $out/share/cub3d
          cp -r ../milestone-4/cub3d/assets/{maps,textures} $out/share/cub3d/
        '';
      };

      # The 3DS build cross-compiles its libraries too, so it builds from the
      # repo root, which only adds libft, ft_printf, gnl and cub3d on 3DS
      cub3d-3ds = let
        pkgs' = import inputs.nixpkgs {
          inherit system;
          overlays = [inputs.devkitNix.overlays.default];
        };
      in
        lib.warn "The 3DS port of cub3d may take a while to build, as devkitPro needs to be downloaded"
        pkgs'.devkitNix.stdenvARM.mkDerivation {
          pname = "cub3d-3ds";
          inherit version meta;

          src = lib.fileset.toSource {
            root = ../..;
            fileset = lib.fileset.unions [
              ../../CMakeLists.txt
              ../../cmake
              ../../milestone-0/libft
              ../../milestone-1/ft_printf
              ../../milestone-1/get_next_line
              ./.
            ];
          };

          # stdenvARM overwrites nativeBuildInputs, so cmake is called by path
          # rather than through its setup hook
          configurePhase = ''
            runHook preConfigure

            ${lib.getExe pkgs.cmake} -B build -S . \
              -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/3DS.cmake" \
              -DBUILD_TESTING=OFF

            runHook postConfigure
          '';

          buildPhase = ''
            runHook preBuild

            ${lib.getExe pkgs.cmake} --build build --target cub3d -j$NIX_BUILD_CORES
            cd build

            runHook postBuild
          '';

          installPhase = ''
            runHook preInstall

            mkdir -p $out/bin
            install -vm 644 milestone-4/cub3d/cub3d.3dsx milestone-4/cub3d/cub3d.smdh \
              bin/cub3d.elf $out/bin/
            for ext in 3dsx smdh elf; do
              ln -sv cub3d.$ext $out/bin/cub3d-${version}.$ext
            done

            runHook postInstall
          '';

          # Static ARM binaries: nothing for patchelf or strip to do
          dontFixup = true;
        };
    };
  };
}
