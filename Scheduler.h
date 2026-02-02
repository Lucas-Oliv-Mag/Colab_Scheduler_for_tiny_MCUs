#ifndef SCHEDULER_inc
#define SCHEDULER_inc

#ifndef SCHEDULER_EXCLUDE   // Caso o usuario nao queira utilizar o scheduler.

#include <stdlib.h>
#include <Core/Lib_config.h>

#pragma region USER_MACROS

    #ifndef _MAX_TASK_COUNT
       #define _MAX_TASK_COUNT 10U           // Define o numero maximo de Tasks na ativa
    #endif

    #ifndef _MAX_DELAY_IN_TICKS
       #define _MAX_DELAY_IN_TICKS 10000U    // Define o atraso maximo de uma task
    #endif

    #define HIGH_PRIORITY_TURNS 50
    #define MEDIUM_PRIORITY_TURNS 100
    #define LOW_PRIORITY_TURNS 500

#pragma endregion 



#pragma region Tipos basicos


    typedef enum TASK_REPORT_MSG{

        Sch_Blocked_err,    // Quando o scheduler esta bloqueado para uso.
        Sch_Poisoned_err,   // Quando o scheduler esta descontinuado.
        Sch_Full_err,       // Quando a lista de task ja esta cheia de mais.
        Sch_Priority_err,   // Quando a prioridade nao esta mais disponivel.
        Sch_Paramter_err,   // Houve um erro na passagem dos parametros.
        Sch_TaskAlready_exist,
        Sch_BufOvrflw_err,
        Sch_AllRight,        // Retorno de funcao bem sucedida.
        Sch_Corromped_err,   // A estrutura da lista esta comprometida.
        Sch_Checksum_err     // Erro de checksum.


    }TaskReport_t;

    typedef enum vTask_state{

        Task_Unintialized = 0, // Retorna que a task nao foi atribuida ainda.
        Task_Bloqued      = 1, // Retorna que a Task esta bloqueada.
        Task_Running      = 2, // a Task atualmente esta em execucao.
        Task_Waiting      = 3, // a Task esta em estado de espera.
        Task_Poisoned     = 4  // a Task foi descontinuada.

    }vTaskStatus_t;

    typedef enum Scheduler_State{

        Sch_unintialized = 0, // o Scheduler ainda nao foi inicializado.
        Sch_Configured   = 1, // o Scheduler foi configurado.
        Sch_Running      = 2, // o Scheduler esta ativo.
        Sch_Waiting      = 3, // o Scheduler esta em estado de espera.
        Sch_Blocked      = 4 //  o Scheduler esta bloqueado para uso.

    }SchedulerState_t;


    typedef enum TASK_PRIORITY{

        Task_Max_Priority,
        Task_High_Priority,
        Task_Medium_Priority,
        Task_Low_Priority,
        Task_Minimium_Priority

    }TaskPriority_t;

#pragma endregion


typedef struct SCHEDULER_HOLDER Scheduler_t;

#pragma region INTER_VARS

    
    typedef void (*vFunc_t)(void *);  // Ponteiro de funcao com retorno nulo
    typedef TaskReport_t (*_sch_Func_t)(void*); // Ponteiro de funcao com retorno de Task Report_t
    typedef TaskReport_t (*_sch_Push_fn)( void(*Func)(void), TaskPriority_t Priority, uint16_t Delay_in_ticks);
    typedef TaskReport_t (*_sch_Def_fn) ( void(*Func)(void), TaskPriority_t Priority, uint16_t Delay_in_ticks, vTaskStatus_t Status, uint16_t Actual_Count);
    typedef TaskReport_t (*_sch_Pop_fn) ( void(*Func)(void));
    typedef TaskReport_t (*_sch_Call_fn)( Scheduler_t * Scheduler);


#pragma endregion 




#pragma region Estruturas basicas

typedef struct TaskHolder{

    vFunc_t Task;   // Ponteiro da funcao void.

    struct{
        uint16_t Period:16;
        uint16_t Delay:16;
    }Time;

    struct{
        uint32_t Status:8;  // Indica o estado atual da func
        uint32_t Priority:8;    // Diz a prioridade da tarefa
        uint32_t Checksum:16;    // Checksum para validar, vai ser igual a 
    }Config;

}TaskHolder_t;



typedef struct SCHEDULER_HOLDER{

    TaskHolder_t * Tasks; // Ponteiro para a lista de tarefas.

    struct{

        uint32_t State:4;           // Guarda o estado atual do scheduler
        uint32_t Last_Mensage:4;    // Ultima mensagem da quele scheduler.
        uint32_t Tasks_Counter:8;   // Contador de quantas task existem atualmente ativas.
        uint32_t List_Lenght:8;     // O tamanho da lista.
        uint32_t Actual_Task:8;     // Armazena o indice da task atual.

    }config;

    uint16_t Checksum; // Armazena o valor de checksum para validar o scheduler.

}Scheduler_t;


struct SCHEDULER_INTERFACE{

        // Declaracao dos ponteiros de vetor e handler para simular POO.

        Scheduler_t * Actual; // Aponta para o Scheduler atual.

        vFunc_t Run; // 

        _sch_Pop_fn Pop; // Retira uma tarefa da lista.

        _sch_Push_fn Push; // Adiciona uma tarefa a lista.

        _sch_Def_fn Def;  // Define os parametros de uma tarefa.

        _sch_Call_fn Call; // Funcao altera o scheduler atual.


};


/* Checksum vai ser igual



  Checksum - Endereco Scheduler dobrado a 4 bytes ^ Chave magica

 XOR - Endereco do Scheduler ^ Endereco da task ^ Ponteiro da funcao.


*/
#pragma endregion


#pragma region Funcoes globais

    void Scheduler_init(Scheduler_t * _Scheduler, TaskHolder_t * List_of_Task, uint8_t List_Lenght);

#pragma endregion


#pragma region Proto funcoes internas

#pragma endregion

#pragma region Declaracao da implementacao do Scheduler

    //extern volatile Scheduler_t Scheduler_main; 
    extern volatile struct SCHEDULER_INTERFACE Scheduler;

#pragma endregion

#endif // Exclude Lib.

#endif // Head Guard.
