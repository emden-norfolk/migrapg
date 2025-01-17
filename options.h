struct migrapg_opts
{
	char	   *dbname;
	char	   *host;
	char	   *port;
	char	   *username;
	char	   *password;
};

void parse_options(int argc, char **argv, struct migrapg_opts *options);
