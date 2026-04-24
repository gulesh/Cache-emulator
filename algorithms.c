#include <stdio.h>
#include <stdlib.h>
#include "arguments.h"
#include "cpu.h"

#define DOUBLE_SIZE 8 
#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern CPU *cpu;

void run_daxpy(Arguments *args) {
    int n = args->dim;
    double D = 3.0; //value in register

    // Memory layout in RAM 
    #define ADDR_A(i)   ((uint32_t)((i) * DOUBLE_SIZE))
    #define ADDR_B(i)   ((uint32_t)((n + (i)) * DOUBLE_SIZE))
    #define ADDR_C(i)   ((uint32_t)((2*n + (i)) * DOUBLE_SIZE))

    // --- init: A[i]=i,  B[i]=2*i,  C[i]=0 ---
    for (int i = 0; i < n; i++) {
        store_double(cpu, ADDR_A(i), (double)i);
        store_double(cpu, ADDR_B(i), (double)(2 * i));
        store_double(cpu, ADDR_C(i), 0.0);
    }

    // daxpy algorithm pseudo machine code 
    for(int i = 0; i < n; i++){
        double a_i = load_double(cpu, ADDR_A(i));
        double b_i = load_double(cpu, ADDR_B(i));
        double temp = mult_double(cpu, D, a_i);
        double result = add_double(cpu, temp, b_i);
        store_double(cpu, ADDR_C(i), result);
    }

    #undef ADDR_A
    #undef ADDR_B
    #undef ADDR_C
}

void run_mxm(Arguments *args) {
    int n = args->dim;

    // Memory layout in RAM 
    #define ADDR_A(i, j)   ((uint32_t)((i * n + j) * DOUBLE_SIZE))
    #define ADDR_B(i, j)   ((uint32_t)((n * n + (i * n + j)) * DOUBLE_SIZE))
    #define ADDR_C(i, j)   ((uint32_t)((2 * n * n + (i * n + j)) * DOUBLE_SIZE))

    // --- init: A[i][j]=i*n+j,  B[i][j]=2*(i*n+j),  C[i][j]=0 ---
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            store_double(cpu, ADDR_A(i, j), (double)(i * n + j));
            store_double(cpu, ADDR_B(i, j), (double)(2 * (i * n + j)));
            store_double(cpu, ADDR_C(i, j), 0.0);
        }
    }

    // // --- mxm: C = A x B ---
    for(int i = 0; i < n; i++) {
        for(int j = 0; j < n; j++){
            double sum = 0; //this will be in register
            for(int k = 0; k < n; k++){
                double a_i = load_double(cpu, ADDR_A(i, k));
                double b_i = load_double(cpu, ADDR_B(k, j));
                double temp = mult_double(cpu, a_i, b_i);
                sum = add_double(cpu, sum, temp);
            }
            store_double(cpu, ADDR_C(i, j), sum);
        }
    }
    
    // --- mxm: C = A x B (i-k-j order) ---
    // for (int i = 0; i < n; i++)
    // {
    //     for (int k = 0; k < n; k++)
    //     {
    //         double a_ik = load_double(cpu, ADDR_A(i, k));
    //         for (int j = 0; j < n; j++)
    //         {
    //             double b_kj = load_double(cpu, ADDR_B(k, j));
    //             double temp = mult_double(cpu, a_ik, b_kj);
    //             double c_ij = load_double(cpu, ADDR_C(i, j));
    //             double new_c = add_double(cpu, c_ij, temp);
    //             store_double(cpu, ADDR_C(i, j), new_c);
    //         }
    //     }
    // }

    #undef ADDR_A
    #undef ADDR_B
    #undef ADDR_C
}

void run_mxm_block(Arguments *args) {
    int n = args->dim;
    int f = args->blocking_factor;

    #define ADDR_A(i, j)   ((uint32_t)((i * n + j) * DOUBLE_SIZE))
    #define ADDR_B(i, j)   ((uint32_t)((n * n + (i * n + j)) * DOUBLE_SIZE))
    #define ADDR_C(i, j)   ((uint32_t)((2 * n * n + (i * n + j)) * DOUBLE_SIZE))

    // --- init: A[i][j]=i*n+j,  B[i][j]=2*(i*n+j),  C[i][j]=0 ---
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            store_double(cpu, ADDR_A(i, j), (double)(i * n + j));
            store_double(cpu, ADDR_B(i, j), (double)(2 * (i * n + j)));
            store_double(cpu, ADDR_C(i, j), 0.0);
        }
    }

    //tiles matrix multiplication pseudo machine code
    for(int ii = 0; ii < n; ii += f){
        for(int jj = 0; jj < n; jj += f){
            for(int kk = 0; kk < n; kk += f){
                for(int i = ii; i < ii + f && i < n; i++){
                    for(int j = jj; j < jj + f && j < n; j++){
                        // load current partial sum 
                        double sum = load_double(cpu, ADDR_C(i, j));
                        for(int k = kk; k < kk + f && k < n; k++){
                            double a_ik = load_double(cpu, ADDR_A(i, k));
                            double b_kj = load_double(cpu, ADDR_B(k, j));
                            double temp = mult_double(cpu, a_ik, b_kj);
                            sum = add_double(cpu, sum, temp);
                        }
                        store_double(cpu, ADDR_C(i, j), sum);
                    }
                }
            }
        }
    }
    // // --- mxm_blocked: C = A x B (i-k-j order within tiles) ---
    // for (int ii = 0; ii < n; ii += f)
    // {
    //     for (int kk = 0; kk < n; kk += f)
    //     {
    //         for (int jj = 0; jj < n; jj += f)
    //         {
    //             for (int i = ii; i < ii + f && i < n; i++)
    //             {
    //                 for (int k = kk; k < kk + f && k < n; k++)
    //                 {
    //                     double a_ik = load_double(cpu, ADDR_A(i, k));
    //                     for (int j = jj; j < jj + f && j < n; j++)
    //                     {
    //                         double b_kj = load_double(cpu, ADDR_B(k, j));
    //                         double temp = mult_double(cpu, a_ik, b_kj);
    //                         double c_ij = load_double(cpu, ADDR_C(i, j));
    //                         double new_c = add_double(cpu, c_ij, temp);
    //                         store_double(cpu, ADDR_C(i, j), new_c);
    //                     }
    //                 }
    //             }
    //         }
    //     }
    // }

    #undef ADDR_A
    #undef ADDR_B
    #undef ADDR_C
}
