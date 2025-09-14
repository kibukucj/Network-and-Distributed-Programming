#include "calculator.h"

double *add_1_svc(struct operands *op, struct svc_req *rqstp) {
    static double result;
    result = op->num1 + op->num2;
    return &result;
}

double *subtract_1_svc(struct operands *op, struct svc_req *rqstp) {
    static double result;
    result = op->num1 - op->num2;
    return &result;
}

double *multiply_1_svc(struct operands *op, struct svc_req *rqstp) {
    static double result;
    result = op->num1 * op->num2;
    return &result;
}

double *divide_1_svc(struct operands *op, struct svc_req *rqstp) {
    static double result;
    if (op->num2 == 0) {
        result = 0; 
    } else {
        result = op->num1 / op->num2;
    }
    return &result;
}
