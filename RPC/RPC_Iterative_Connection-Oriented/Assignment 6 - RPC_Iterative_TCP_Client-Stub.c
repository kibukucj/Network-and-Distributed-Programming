#include <memory.h> /* for memset */
#include "calculator.h"

/* Default timeout can be changed using clnt_control() */
static struct timeval TIMEOUT = { 25, 0 };

double *
add_1(operands *argp, CLIENT *clnt)
{
	static double clnt_res; // Result variable to hold the response

	// Initialize the result variable to zero
	// This is important to ensure that the memory is clean before use
	// memset is used to set all bytes of clnt_res to zero
	memset((char *)&clnt_res, 0, sizeof(clnt_res));
	if (clnt_call (clnt, ADD,
		(xdrproc_t) xdr_operands, (caddr_t) argp, // Call the ADD procedure
		(xdrproc_t) xdr_double, (caddr_t) &clnt_res, // Expecting a double result
		// The TIMEOUT variable defines how long to wait for a response
		TIMEOUT) != RPC_SUCCESS) { // Check if the call was successful
		// If the call failed, return NULL
		// This indicates that there was an error in the RPC call
		return (NULL);
	}
	return (&clnt_res);
}

double *
subtract_1(operands *argp, CLIENT *clnt)
{
	static double clnt_res;

	memset((char *)&clnt_res, 0, sizeof(clnt_res));
	if (clnt_call (clnt, SUBTRACT,
		(xdrproc_t) xdr_operands, (caddr_t) argp,
		(xdrproc_t) xdr_double, (caddr_t) &clnt_res,
		TIMEOUT) != RPC_SUCCESS) {
		return (NULL);
	}
	return (&clnt_res);
}

double *
multiply_1(operands *argp, CLIENT *clnt)
{
	static double clnt_res;

	memset((char *)&clnt_res, 0, sizeof(clnt_res));
	if (clnt_call (clnt, MULTIPLY,
		(xdrproc_t) xdr_operands, (caddr_t) argp,
		(xdrproc_t) xdr_double, (caddr_t) &clnt_res,
		TIMEOUT) != RPC_SUCCESS) {
		return (NULL);
	}
	return (&clnt_res);
}

double *
divide_1(operands *argp, CLIENT *clnt)
{
	static double clnt_res;

	memset((char *)&clnt_res, 0, sizeof(clnt_res));
	if (clnt_call (clnt, DIVIDE,
		(xdrproc_t) xdr_operands, (caddr_t) argp,
		(xdrproc_t) xdr_double, (caddr_t) &clnt_res,
		TIMEOUT) != RPC_SUCCESS) {
		return (NULL);
	}
	return (&clnt_res);
}
