{
  perSystem = {mkFtPackage, ...}: {
    packages.get_next_line = mkFtPackage {
      dir = "milestone-1/get_next_line";
      description = "A text input and processing library";
      library = true;
      deps = ["libft"];
    };
  };
}
