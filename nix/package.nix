{ lib
, stdenv
, cmake
, extra-cmake-modules
, kwin
, wrapQtAppsHook
, qttools
, qtwayland
, qtsvg
}:

stdenv.mkDerivation rec {
  pname = "kwin-better-blur";
  version = "1.5.0";

  src = ./..;

  cmakeFlags = [ "-DBUILD_TESTING=ON" ];

  doCheck = true;

  nativeBuildInputs = [
    cmake
    extra-cmake-modules
    wrapQtAppsHook
  ];

  buildInputs = [
    kwin
    qttools
    qtwayland
    qtsvg
  ];

  meta = with lib; {
    description = "Fork of the KWin Blur effect for KDE Plasma 6 with additional features (including force blur) and bug fixes";
    license = licenses.gpl3;
    homepage = "https://github.com/taj-ny/kwin-effects-forceblur";
  };
}
