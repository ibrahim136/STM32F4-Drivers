#ifndef SPI_H
#define SPI_H

typedef enum{
    SPI_OK,
    SPI_IsEnabled,

    SPI_InvalidSPINo,
    SPI_InvalidPtr,
    SPI_InvalidMasterSlaveMode,
    SPI_InvalidDFF,
    SPI_InvalidCPHA,
    SPI_InvalidCPOL,
    SPI_InvalidBR,
    SPI_InvalidLSBFIRST,
    SPI_InvalidCRC,
    SPI_InvalidSPI_NSS_Mode,
}SPI_Error_Status_t;

typedef enum{
    SPI_1,
    SPI_2,
    SPI_3,
    SPI_4,
    SPI_Count,
}SPI_No_t;

typedef enum{
    Master_Mode,
    Slave_Mode
}MASTER_SLAVE_MODE_t;

typedef enum{
    _8_bit,
    _16_bit
}DFF_t;

typedef enum{
    read_at_first_transition,
    read_at_second_transition
}CPHA_t;

typedef enum{
    low_when_idel,
    high_when_idel
}CPOL_t;

typedef enum{
    fPCLK_2,
    fPCLK_4,
    fPCLK_8,
    fPCLK_16,
    fPCLK_32,
    fPCLK_64,
    fPCLK_128,
    fPCLK_256
}BR_t;

typedef enum{
    MSB_transmitted_first,
    LSB_transmitted_first
}LSBFIRST_t;

typedef enum{
    CRC_Enable,
    CRC_Disable
}CRC_t;

typedef enum{
    SPI_NSS_Software,
    SPI_NSS_Hardware_Input,
    SPI_NSS_Hardware_Output
}SPI_NSS_Mode_t;

typedef struct{
    MASTER_SLAVE_MODE_t Mode;
    DFF_t DFF;
    CPHA_t CPHA;
    CPOL_t CPOL;
    BR_t BR;
    LSBFIRST_t LSBFIRST;
    CRC_t CRC;
    SPI_NSS_Mode_t SPI_NSS_Mode;
}SPI_cfg_t;


SPI_Error_Status_t SPI_enuInit(SPI_No_t Copy_enuSPI_No, SPI_cfg_t * Ref_strSPI_cfg);

#endif