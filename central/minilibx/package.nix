{
  perSystem = {
    mkFtPackage,
    pkgs,
    ...
  }: {
    packages.minilibx = mkFtPackage {
      dir = "central/minilibx";
      description = "MiniLibX, the 42 graphics library, for X11";
      library = true;
      nativeBuildInputs = [pkgs.patch];
      propagatedBuildInputs = [pkgs.libx11 pkgs.libxext pkgs.xorgproto];
    };
  };
}
