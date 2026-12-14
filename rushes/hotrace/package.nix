{
  perSystem = {mkFtPackage, ...}: {
    packages.hotrace = mkFtPackage {
      dir = "rushes/hotrace";
      description = "A fast key-value lookup on standard input";
      deps = ["libft" "get_next_line"];
      mainProgram = "hotrace";
    };
  };
}
