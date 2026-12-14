{
  perSystem = {mkFtPackage, ...}: {
    packages.push_swap = mkFtPackage {
      dir = "milestone-2/push_swap";
      description = "Sorts integers with two stacks and a limited set of operations, with a checker";
      deps = ["libft" "get_next_line"];
      mainProgram = "push_swap";
    };
  };
}
