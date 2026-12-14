{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp08 = mkFtPackage {
      dir = "milestone-5/cpp08";
      description = "The exercises of C++ module 08";
    };
  };
}
