#ifndef CLIENT_STUB_H
#define CLIENT_STUB_H

// RPC math operations
int add(double a, double b, double* result_out);
int subtract(double a, double b, double* result_out);
int multiply(double a, double b, double* result_out);
int divide(double a, double b, double* result_out);

// RPC quit + cleanup
int quit();
void close_rpc_socket();

#endif // CLIENT_STUB_H
