settings plugin
===============

Serves the server's settings as JSON at http://<host>:<port>/settings/ on
the game port, so a server list or a stats tool can read them without
joining the game. Load it with:

  -loadplugin settings

The answer is what any player is told on join:

  {
    "version": "2.4.33...",          the build, as /serverquery says it
    "protocol": "BZFS0221",
    "bzdb": { "_tankSpeed": "25.0", ... },   every BZDB variable
    "groups": {
      "EVERYONE": ["spawn", "talk", ...],    as /groupperms lists them
      "VERIFIED": ["poll", "vote", ...]
    },
    "plugins": ["Fast Map", "Settings"]      only if EVERYONE or VERIFIED
  }                                          has LISTPLUGINS

Only the EVERYONE and VERIFIED groups are sent.

The plugin needs nothing else loaded; it brings up bzfs's HTTP handling on
the game port itself, as fastmap does.
