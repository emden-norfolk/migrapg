Plan:

 * Refer to the flask-migratepg plugin. Follow the SQL file covnentions
   therein.  Develop a CLI tool that will acheive the same, but as a standalone
   framework-agnostic utility.
 * Optionally parse .pgpass to find password and username credentials.
 * Follow the C coding conventions and Meson build structure under libwrouter.
 * Add Python plugins for Starlette, Flask, and other similar frameworks that
   provide a CLI with them, and thereby wrap the CLI migration tool with the
   CLI of the framework.

The two submodules in this repository are provided as a reference and will be
removed in the future.
