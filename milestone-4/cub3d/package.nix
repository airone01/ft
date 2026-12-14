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
    mkFtPackage,
    pkgs,
    system,
    ...
  }: let
    cub3d = args:
      mkFtPackage ({
          dir = "milestone-4/cub3d";
          inherit (meta) description;
          mainProgram = "cub3d_bonus";

          postInstall = ''
            mkdir -p $out/share/cub3d
            cp -r ../milestone-4/cub3d/assets/{maps,textures} $out/share/cub3d/
          '';
        }
        // args);
  in {
    packages = {
      # Installs cub3d and cub3d_bonus, plus the maps and textures in
      # share/cub3d. Run e.g. `cub3d_bonus $out/share/cub3d/maps/games/<map>.cub`
      cub3d = cub3d {deps = ["libft" "ft_printf" "get_next_line" "minilibx"];};

      # With the SDL2 PAL (CUB3D_PAL=sdl2): no MiniLibX
      cub3d-sdl2 = cub3d {
        pname = "cub3d-sdl2";
        deps = ["libft" "ft_printf" "get_next_line"];
        buildInputs = [pkgs.SDL2];
        cmakeFlags = [(lib.cmakeFeature "CUB3D_PAL" "sdl2")];
      };

      # The 3DS build cross-compiles its libraries too, so it builds from the
      # repo root, which only adds libft, ft_printf, gnl and cub3d on 3DS
      cub3d-3ds = let
        pkgs' = import inputs.nixpkgs {
          inherit system;
          overlays = [inputs.devkitNix.overlays.default];
        };
      in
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
