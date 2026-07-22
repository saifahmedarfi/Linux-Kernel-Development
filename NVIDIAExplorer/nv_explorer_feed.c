// SPDX-License-Identifier: GPL-2.0
// nv_explorer_feed.c — see previous message for full annotated version.
// Build: nvcc -O2 -o nv_explorer_feed userspace/nv_explorer_feed.c -lnvidia-ml
#include <cuda_runtime.h>
#include <nvml.h>
#include <stdio.h>
#include <unistd.h>

#define FEED "/proc/nvidia_explorer_feed"

static int cores_per_sm(int maj, int min){int cc=maj*10+min;switch(cc){
	case 60:return 64;case 61:case 62:return 128;case 70:case 72:return 64;
	case 75:return 64;case 80:return 64;case 86:case 87:return 128;
	case 89:return 128;case 90:return 128;default:return 0;}}
static int tensor_per_sm(int maj){return maj==7?8:(maj>=8?4:0);}
static int rt_per_sm(int maj,int min){int cc=maj*10+min;
	return (cc==75||cc==86||cc==87||cc==89)?1:0;}

int main(void){
	if(nvmlInit_v2()!=NVML_SUCCESS){fprintf(stderr,"nvmlInit failed\n");return 1;}
	nvmlDevice_t nv;
	if(nvmlDeviceGetHandleByIndex_v2(0,&nv)!=NVML_SUCCESS){fprintf(stderr,"no device\n");return 1;}
	cudaDeviceProp p;
	if(cudaGetDeviceProperties(&p,0)!=cudaSuccess){fprintf(stderr,"cuda props failed\n");return 1;}
	int cps=cores_per_sm(p.major,p.minor);
	int cuda=cps?cps*p.multiProcessorCount:0;
	int tc=tensor_per_sm(p.major)*p.multiProcessorCount;
	int rtc=rt_per_sm(p.major,p.minor)*p.multiProcessorCount;
	double bw=2.0*(double)p.memoryClockRate*(p.memoryBusWidth/8.0)/1e6;
	char drv[NVML_SYSTEM_DRIVER_VERSION_BUFFER_SIZE]="";
	char vbios[NVML_DEVICE_VBIOS_VERSION_BUFFER_SIZE]="";
	nvmlSystemGetDriverVersion(drv,sizeof(drv));
	nvmlDeviceGetVbiosVersion(nv,vbios,sizeof(vbios));
	for(;;){
		unsigned int temp=0,fan=0,power=0,plim=0,core=0,smc=0,mem=0;
		nvmlUtilization_t u={0,0}; unsigned long long thr=0;
		nvmlDeviceGetTemperature(nv,NVML_TEMPERATURE_GPU,&temp);
		nvmlDeviceGetPowerUsage(nv,&power);
		nvmlDeviceGetEnforcedPowerLimit(nv,&plim);
		nvmlDeviceGetClockInfo(nv,NVML_CLOCK_GRAPHICS,&core);
		nvmlDeviceGetClockInfo(nv,NVML_CLOCK_SM,&smc);
		nvmlDeviceGetClockInfo(nv,NVML_CLOCK_MEM,&mem);
		nvmlDeviceGetFanSpeed(nv,&fan);
		nvmlDeviceGetUtilizationRates(nv,&u);
		nvmlDeviceGetCurrentClocksThrottleReasons(nv,&thr);
		FILE*fp=fopen(FEED,"w");
		if(!fp){perror("feed");sleep(2);continue;}
		fprintf(fp,"sm=%d busw=%d memclk_khz=%d l2_bytes=%d regs_sm=%d "
			"shmem_sm=%zu warp=%d ecc=%d async_engines=%d cc_major=%d "
			"cc_minor=%d vram_mb=%.0f name=%s cuda_cores=%d tensor_cores=%d "
			"rt_cores=%d bw_gbps=%.0f temp=%u power_mw=%u plimit_mw=%u "
			"core_mhz=%u sm_mhz=%u mem_mhz=%u fan=%u gpu_util=%u mem_util=%u "
			"throttle=0x%llx driver=%s vbios=%s\n",
			p.multiProcessorCount,p.memoryBusWidth,p.memoryClockRate,
			p.l2CacheSize,p.regsPerMultiprocessor,p.sharedMemPerMultiprocessor,
			p.warpSize,p.ECCEnabled,p.asyncEngineCount,p.major,p.minor,
			p.totalGlobalMem/(1024.0*1024.0),p.name,cuda,tc,rtc,bw,
			temp,power,plim,core,smc,mem,fan,u.gpu,u.memory,thr,drv,vbios);
		fclose(fp);
		sleep(1);
	}
	nvmlShutdown();
	return 0;
}