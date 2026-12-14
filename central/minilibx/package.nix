{
  perSystem = {
    mkFtPackage,
    pkgs,
    ...
  }: {
    packages = {
      minilibx = mkFtPackage {
        dir = "central/minilibx";
        description = "MiniLibX, the 42 graphics library, for X11";
        library = true;
        nativeBuildInputs = [pkgs.patch];
        propagatedBuildInputs = [pkgs.libx11 pkgs.libxext pkgs.xorgproto];
      };

      # The same library and headers, drawing with SDL2 (FT_MLX_BACKEND=sdl2)
      minilibx-sdl2 = mkFtPackage {
        dir = "central/minilibx";
        pname = "minilibx-sdl2";
        description = "MiniLibX, the 42 graphics library, on top of SDL2";
        library = true;
        nativeBuildInputs = [pkgs.patch];
        propagatedBuildInputs = [pkgs.SDL2];
        cmakeFlags = [(pkgs.lib.cmakeFeature "FT_MLX_BACKEND" "sdl2")];
      };
    };
  };
}
