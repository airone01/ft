{
  perSystem = {
    config,
    mkFtPackage,
    ...
  }: {
    packages.libft = mkFtPackage {
      dir = "milestone-0/libft";
      description = "A standard library";
      library = true;
      deps = ["ft_malloc"];
      doCheck = true;
    };
    checks.libft = config.packages.libft;
  };
}
