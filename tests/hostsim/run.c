void sim_init(int n, char **k);
int qf_main(void);
int main(int argc, char **argv){ sim_init(argc-1, argv+1); return qf_main(); }
