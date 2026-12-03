#include "GatherDataHandlerMemory.h"


int times=0;

extern int heartState;
//把数据转换结束存放到这个结构体里面
GatherTargetData targetData;

//数据清洗
u8 clearData(GatherData *data){

    if (data->temp>=166)
    {
        times++;
        //如果连续10次都是异常 认为设备故障了
        if (times>=10)
        {
            //让心跳灯包故障状态 --- 常亮
            times=0;
            heartState=0;

            return 0;
        }
        return 1; 
    }else{
        times = 0;
        //让心跳灯恢复正常
        heartState=1;
        return 0;

    }
    

}

void processData(GatherData *data){
    targetData.temp=data->temp;
    targetData.humi=data->humi;
    targetData.smoke=(data->smoke/40)>100?100:(data->smoke/40);
    targetData.sunshine=(100-(data->sunshine/40))>100?100:(100-(data->sunshine/40));
    targetData.raidrop=data->raidrop;
}


//通过串口打印处理后的数据
void printTargetData(void)
{
    printf("temp:%d humi:%d smoke:%d sunshine:%d raidrop:%d\r\n",
           targetData.temp, targetData.humi, targetData.smoke,
           targetData.sunshine, targetData.raidrop);
}


void dataHandler(GatherData *data){
    
    //非空判断
    if(data==NULL){
        printf("data source is NULL \r\n");
        return;
    }
    //做数据滤波 清洗
    u8 state =  clearData(data);
    if (state) return;
    //数据转换
    processData(data);
    
}