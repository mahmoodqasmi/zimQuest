PORTNAME=       zimquest
DISTVERSION=    1.0
CATEGORIES=     www

MAINTAINER=     Mahmood Shakir Qasmi (not@thistime)
COMMENT=        GTK desktop frontend for browsing local ZIM archives
WWW=            https://github.com/mahmoodqasmi/zimQuest

LICENSE=        MIT
LICENSE_FILE=   ${WRKSRC}/LICENSE

# Replace the account with the GitHub owner before publishing the port.
USE_GITHUB=     yes
GH_ACCOUNT=     YOUR_GITHUB_USERNAME
GH_PROJECT=     zimQuest
GH_TAGNAME=     v${DISTVERSION}

USES=           cmake gnome pkgconfig
USE_GNOME=      gtk30

# CMake prefers WebKitGTK 4.1 on FreeBSD. This library dependency also
# records the selected WebKitGTK flavour as a runtime package dependency.
LIB_DEPENDS=    libwebkit2gtk-4.1.so:www/webkit2-gtk

# zimQuest launches this executable at runtime; pkg installs the dependency
# automatically when installing a package built from this port.
RUN_DEPENDS=    kiwix-tools>0:www/kiwix-tools

.include <bsd.port.mk>
