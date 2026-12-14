{
  perSystem = {mkFtPackage, ...}: {
    packages.ft_printf = mkFtPackage {
      dir = "milestone-1/ft_printf";
      description = "A text output and processing library";
      library = true;
      deps = ["libft"];
    };
  };
}
