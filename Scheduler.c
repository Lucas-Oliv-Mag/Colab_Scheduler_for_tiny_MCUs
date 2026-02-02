#ifndef SCHEDULER_src
#define SCHEDULER_src


#ifndef SCHEDULER_EXCLUDE

#include <Core/Scheduler.h>


volatile struct SCHEDULER_INTERFACE Scheduler; // Definicaoo do Scheduler.

/**
 * @brief Handler de Hard Fault, Caso houver um erro critico no Scheduler.
 * 
 */
__attribute__((weak)) void Scheduler_Fault(){ 

    while(1){

        do{}while(0); //Nop op.

    }

}


// FUNCOES DE VALIDACAO DO SCHEDULER

static inline TaskReport_t _Scheduler_check(){

    SchedulerState_t Report = Scheduler.Actual->config.State;
    if( (!!(Report != Sch_Running)) && (!!(Report != Sch_Configured))){ return Sch_Blocked_err; }           // Erro por Scheduler bloqueado para configuracao.

    return Sch_AllRight;

}

static inline TaskReport_t _Param_check(void (*Task)(void), TaskPriority_t Priority, uint16_t Delay_in_ticks, vTaskStatus_t Status){

    if(Task == NULL){ return Sch_Paramter_err; }

    if(Delay_in_ticks > _MAX_DELAY_IN_TICKS){ return Sch_Paramter_err;} // Erro por muito delay.

    switch (Priority) { //Detecta erro por passar prioridade invalida.

    case Task_High_Priority:      break;
    case Task_Max_Priority:       break;
    case Task_Low_Priority:       break;
    case Task_Medium_Priority:    break;
    default: return Sch_Paramter_err;  break;   
    }

    switch (Status) {

    case Task_Unintialized:break;
    case Task_Bloqued:  break;
    case Task_Running:  break;
    case Task_Waiting:  break;
    case Task_Poisoned: break;
    default: return Sch_Paramter_err;  break;   
    }

    return Sch_AllRight;

}







// METODOS DE MANIPULACAO DO SCHEDULER

static void Run(){

    /*
    static volatile Priority_t Priority_Filter; 
    static volatile uint8_t Counter = 0;

    Priority_Filter = High_Priority;
    */

    for(uint8_t i = 0; i < Scheduler.Actual->config.List_Lenght; i++){

        if(Scheduler.Actual->Tasks[i].Config.Status == Task_Running){

                if(Scheduler.Actual->Tasks[i].Time.Delay == 0) {  // Confere se o delay ja passou

                    Scheduler.Actual->Tasks[i].Task(NULL); // Executa task
                    Scheduler.Actual->Tasks[i].Time.Delay = Scheduler.Actual->Tasks[i].Time.Period; // Recarrega delay

                }else{

                    Scheduler.Actual->Tasks[i].Time.Delay--;

                }
    
        }

    }


    //return Sch_AllRight;
}



/**
 * @brief 
 * 
 * @return TaskReport_t 
 */
static TaskReport_t Def(void (*Task)(void), TaskPriority_t Priority, uint32_t Delay, vTaskStatus_t Status, uint32_t Actual_Delay){

    SchedulerState_t Old_State = 0;
    TaskReport_t Report;

    Report = _Param_check(Task,Priority,Delay,Status);
    if(Report != Sch_AllRight){ goto _sch_Def_Error_Handler;}

    Report = _Scheduler_check();
    if(Report != Sch_AllRight){ goto _sch_Def_Error_Handler;}

    Old_State = Scheduler.Actual->config.State;

    Scheduler.Actual->config.State = Sch_Blocked;
    
    for(uint8_t i = 0 ; i < _MAX_TASK_COUNT; i++){

        if(Scheduler.Actual->Tasks[i].Task == (vFunc_t)Task){

            Scheduler.Actual->Tasks[i].Config.Status = Status;
            Scheduler.Actual->Tasks[i].Time.Delay = Delay;
            Scheduler.Actual->Tasks[i].Time.Period = Actual_Delay;
            Scheduler.Actual->Tasks[i].Config.Priority = Priority;

            Scheduler.Actual->config.State = Old_State;
            return Sch_AllRight;

        }

    }


    Report = Sch_Paramter_err;

    _sch_Def_Error_Handler:

    Scheduler.Actual->config.State = Old_State;
    
    return Report;

}


static TaskReport_t Pop(vFunc_t Task){

    TaskReport_t Report;
    SchedulerState_t Old_State = 0;

    Report = _Scheduler_check();
    if(Report != Sch_AllRight){ return Report;}

    Old_State = Scheduler.Actual->config.State;


    Scheduler.Actual->config.State = Sch_Blocked;
    
    for(uint8_t i = 0 ; i < _MAX_TASK_COUNT; i++){

        if(Scheduler.Actual->Tasks[i].Task == Task){

            Scheduler.Actual->Tasks[i].Config.Status = Task_Unintialized;
            Scheduler.Actual->Tasks[i].Task   = NULL;

            Scheduler.Actual->config.Actual_Task--;

            Scheduler.Actual->config.State = Old_State;
            return Sch_AllRight;

        }

    }

    Report = Sch_Paramter_err;
    return Report;

}


/**
 * @brief Preocura na lista de Task se uma instancia ja existe pelo nick
 * 
 * @param Nick o Nome identico ao da task
 * @return TaskReport_t Retornara Allright caso nao encontre, e Erro de parametro no contrario.
 */
static inline TaskReport_t _Scheduler_Search_Duplicate( vFunc_t Nickname){


    for(uint8_t i = 0; i < Scheduler.Actual->config.Tasks_Counter; i++)
    {
        if(Scheduler.Actual->Tasks[i].Task == Nickname){  return Sch_TaskAlready_exist;}
    }
    
    return Sch_AllRight;
      
}



/**
 * @brief Insere uma task na agenda do Scheduler.
 * 
 * @param Task 
 * @return TaskReport_t Mensagem de retorno sobre a execucao do metodo.
 */
static TaskReport_t Push(void (*Task)(void), TaskPriority_t Priority, uint32_t Delay_in_ticks){  

    SchedulerState_t Old_State = 0x00;
    volatile TaskHolder_t * Temp = NULL;
    TaskReport_t Report;
    uint8_t Free_Slot = 0;
    uint8_t i;

    // Verificacao dos parametros
    Report =_Param_check(Task,Priority,Delay_in_ticks,Task_Running);    
    if(Report != Sch_AllRight){ goto _Sch_Push_Fault_Hander; }  

    Report =_Scheduler_check(); // Verifica a integridade da lista, e se esta disponivel.
    if(Report != Sch_AllRight){ goto _Sch_Push_Fault_Hander;}    // Caso nao esteja autorizada ele retorna o relatorio

    if(Scheduler.Actual->config.Actual_Task >= Scheduler.Actual->config.List_Lenght){ Report = Sch_Full_err; goto _Sch_Push_Fault_Hander;}  // Erro por numero de tasks disponiveis acabou.

    Old_State = Scheduler.Actual->config.State;
    Scheduler.Actual->config.State = Sch_Blocked;  // Bloqueia a lista para configuracao, evita condicoes de corrida.

    Report = _Scheduler_Search_Duplicate((vFunc_t)Task);    // Verifica se ja esta alocada.
    if(Report != Sch_AllRight){ goto _Sch_Push_Fault_Hander;}


    // Preocura pelo espaco disponivel.
    for(i = 0; i < Scheduler.Actual->config.List_Lenght; i++){


      if(Scheduler.Actual->Tasks[i].Config.Status == Task_Unintialized){ 
        if(Scheduler.Actual->Tasks[i].Task == NULL){
        
            Free_Slot = i;
            break;
        
        }

      }


    }

    if(i >= Scheduler.Actual->config.List_Lenght){ // Scheduler nao achou espaco disponivel de verdade, a lista esta corrompida.

        Scheduler.Actual->config.Last_Mensage = Sch_Corromped_err;   
        Scheduler_Fault();                                     

    }


 // _________________________________________________________________________
 // Todos os assets foram verificados, podendo ir para a inferencia da task.
 // ___________________________________________________________________________


    Temp = &Scheduler.Actual->Tasks[(Free_Slot)]; //Obtem o endereco.
    Temp->Task = (vFunc_t)Task;    
    Temp->Time.Period = Delay_in_ticks;
    Temp->Config.Status = Task_Running;
    Temp->Config.Priority = Priority;
    Temp->Time.Delay = Delay_in_ticks;

    Scheduler.Actual->config.Tasks_Counter ++;

    Report = Sch_AllRight;

 // _____________________________________________________________________
 // FaultHandler interno deste metodo
 //______________________________________________________________________

 _Sch_Push_Fault_Hander:

  Scheduler.Actual->config.State = Old_State;  // Libera o Scheduler novamente.
  return Report;


}

static TaskReport_t Call(Scheduler_t * _Scheduler){

    Scheduler.Actual = _Scheduler;

    // Verificar Scheduler(); (Coming soon)
    return Sch_AllRight;
}
// FUNCOES GLOBAIS

/**
 * @brief Inicia a biblioteca do Scheduler.
 * 
 */
void Scheduler_init(Scheduler_t * _Scheduler, TaskHolder_t * List_of_Task, uint8_t List_Lenght){

    _Scheduler->config.State = Sch_Blocked;
    _Scheduler->config.Tasks_Counter = 0x0U;

    // Atribui as funcoes a API global.
    Scheduler.Def   = (_sch_Def_fn)Def;
    Scheduler.Push  = (_sch_Push_fn)Push;
    Scheduler.Pop   = (_sch_Pop_fn )Pop;
    Scheduler.Call  = (_sch_Call_fn)Call; 
    Scheduler.Run   = (vFunc_t)Run;


    _Scheduler->Tasks = List_of_Task;

    
    _Scheduler->config.List_Lenght = List_Lenght;
    _Scheduler->config.Tasks_Counter = 0x0U;
    _Scheduler->config.Actual_Task = 0x0U;


    for(unsigned int i = 0; i != List_Lenght; i++){  // Limpa os ponteiros da lista de Tasks.

        _Scheduler->Tasks[i].Task = NULL; // Insere um ponteiro nulo a todos os elementos.
        _Scheduler->Tasks[i].Config.Status = Task_Unintialized; // Insere um ponteiro nulo a todos os elementos.

    }


    _Scheduler->config.State = Sch_Configured;

}



#endif // Exclude guard end

#endif // Header guard end