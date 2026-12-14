{
  perSystem = {mkFtPackage, ...}: {
    packages.libunit = mkFtPackage {
      dir = "rushes/libunit";
      description = "A small unit testing framework";
      library = true;
      deps = ["libft"];
    };
  };
}
