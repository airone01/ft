{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp06 = mkFtPackage {
      dir = "milestone-5/cpp06";
      description = "The exercises of C++ module 06";
    };
  };
}
