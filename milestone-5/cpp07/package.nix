{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp07 = mkFtPackage {
      dir = "milestone-5/cpp07";
      description = "The exercises of C++ module 07";
    };
  };
}
