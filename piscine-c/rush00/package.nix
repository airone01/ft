{
  perSystem = {mkFtPackage, ...}: {
    packages.rush00 = mkFtPackage {
      dir = "piscine-c/rush00";
      description = "Draws rectangles with characters";
      deps = ["libft"];
    };
  };
}
