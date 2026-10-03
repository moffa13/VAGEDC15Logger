inline constexpr char MESSAGE_NUMBERS_TXT_DATA[] = R"RAW(0x0004 ; mrmCLV ; xcdCARBM ; Calculated engine load
0x0005 ; anmWTF ; xcdCARBT ; Coolant temperature  ; coolant-temp
0x000B ; ldmP_Llin ; xcdCARBD ; Boost / intake manifold pressure - actual value ; boost-value
0x000C ; dzmNmit ; xcdCARBN ; Engine speed ; rpm|engine-speed
0x000D ; fgmFGAKT ; xcdCARBV ; Current vehicle speed - actual value ; vehicle-speed
0x000F ; anmLTF ; xcdCARBT ; Intake air temperature ; iat
0x0010 ; xcmM_List ; xcdCARBL ; Current air mass flow - actual value in mg/s
0x0011 ; anmPWG ; xcdCARBP ; Accelerator pedal sensor analogue value ; throttle-value
0x0E00 ; edmRSTCD ; xcdUMR1 ; Restart code
0x0E02 ; mrmN_LLBAS ; xcdUMRN ; Idle speed setpoint
0x0E80 ; ehmFARS ; xcdUMRE ; EGR actuator 1
0x0E81 ; ehmFLD_DK ; xcdUMRE ; Boost pressure / throttle actuator ; n75-actual
0x0E82 ; ehmFLDK ; xcdUMRE ; EGR actuator 2
0x0E87 ; ehmFGRS ; xcdUMRE ; Glow relay actuator
0x0E88 ; ehmFAR3 ; xcdUMRE ; 3rd EGR valve
0x0E8A ; ehmFTAV ; xcdUMRE ; Tank shut-off valve
0x0E8F ; ehmFZWP ; xcdUMRE ; Auxiliary run-on pump
0x0E91 ; ehmFKLI0 ; xcdUMRE ; Air conditioning control output 0
0x0E96 ; ehmFDIA ; xcdUMRE ; Diagnostic lamp
0x0E98 ; ehmFGER ; xcdUMRE ; Electric fan
0x0E99 ; ehmFGSK1 ; xcdUMRE ; Glow plug 1 (coolant heating)
0x0E9A ; ehmFGSK2 ; xcdUMRE ; Glow plug 2 (coolant heating)
0x0E9B ; ehmFMIL ; xcdUMRE ; MIL lamp
0x0E9C ; ehmFGSK3 ; xcdUMRE ; 3rd EGR valve
0x0E9D ; ehmFHYL ; xcdUMRE ; Hydraulic fan
0x0E9F ; ehmFML1 ; xcdUMRE ; Engine mount 1 output stage
0x0EAA ; ehmFKSK ; xcdUMRE ; Fuel cooling output stage
0x0EAC ; ehmFTST ; xcdUMRE ; Coolant thermostat
0x0EB0 ; ehmSARS ; xcdUMR256 ; EGR actuator
0x0EB1 ; ehmSLD_DK ; xcdUMR256 ; Boost pressure / throttle actuator
0x0EB2 ; ehmSLDK ; xcdUMR256 ; Throttle actuator
0x0EB7 ; ehmSGRS ; xcdUMR256 ; Glow relay actuator
0x0EB8 ; ehmSAR3 ; xcdUMR256 ; 3rd EGR valve
0x0EB9 ; ehmSEKP ; xcdUMR256 ; Electric fuel pump
0x0EBA ; ehmSTAV ; xcdUMR256 ; Tank shut-off valve
0x0EBD ; ehmSHYL ; xcdUMR256 ; Hydraulic fan
0x0EBF ; ehmSZWP ; xcdUMR256 ; Auxiliary run-on pump
0x0EC1 ; ehmSKLI0 ; xcdUMR256 ; Air conditioning control output 0
0x0EC6 ; ehmSDIA ; xcdUMR256 ; Diagnostic lamp
0x0EC8 ; ehmSGER ; xcdUMR256 ; Electric fan
0x0EC9 ; ehmSGSK1 ; xcdUMR256 ; Glow plug 1 (coolant heating)
0x0ECA ; ehmSGSK2 ; xcdUMR256 ; Glow plug 2 (coolant heating)
0x0ECB ; ehmSMIL ; xcdUMR256 ; MIL lamp
0x0ECF ; mrmM_EPUMP ; xcdUMRM ; M_E injection quantity before pump map
0x0ED0 ; ehmFARSi ; xcdUMRE ; EGR actuator inverted
0x0ED1 ; ehmFLD_DKi ; xcdUMRE ; Boost actuator inverted
0x0ED2 ; ehmD_FARS ; xcdUMRE ; EGR actuator
0x0ED4 ; xcmD_F_ML1 ; xcdUMRE ; Engine mount 1
0x0ED5 ; xcmD_F_ML2 ; xcdUMRE ; Engine mount 2
0x0ED6 ; xcmD_F_MIL ; xcdUMRE ; MIL lamp
0x0ED7 ; xcmD_F_LDK ; xcdUMRE ; EGR actuator 2
0x0EE0 ; aroREG_2 ; xcdUMR1 ; EGR status - closed loop / open loop / shut-off
0x0EE1 ; klmSTAT ; xcdUMR1 ; Air conditioning cut-off status
0x0EE4 ; kumNL_akt ; xcdUMR1 ; Radiator fan run-on
0x0EE8 ; ehmFEKP ; xcdUMRE ; Electric fuel pump
0x0EFA ; ehmSTST ; xcdUMR256 ; Coolant thermostat
0x0F02 ; anmKTF ; xcdUMRT ; Fuel temperature
0x0F06 ; anmWTK ; xcdUMRT ; Coolant temperature (radiator outlet)
0x0F07 ; anmOTF ; xcdUMRT ; Oil temperature sensor ; oil-temp
0x0F09 ; mrmFG_SOLL ; xcdUMRV ; Vehicle speed setpoint
0x0F0A ; fgmBESCH ; xcdUMRB ; Acceleration ; vehicle-acceleration
0x0F0B ; fgm_VzuN ; xcdUMRY ; Vehicle speed to engine speed ratio
0x0F0C ; mrmV_SOLHN ; xcdUMRV ; Road speed limiter - tracked speed setpoint
0x0F0D ; mrmV_SOLEE ; xcdUMRV ; Road speed limiter - maximum speed
0x0F0F ; anmHZA ; xcdUMRT ; Heating request
0x0F10 ; dzmNmit ; xcdUMRN ; Engine speed
0x0F11 ; dzmNSEG ; xcdUMRN ; Secondary engine speed
0x0F1F ; zmmSINKsyn ; xcdUMR1 ; Sync status of engine speed signal processing
0x0F2D ; armM_LBiT ; xcdUMRL ; Current air mass flow - actual value
0x0F30 ; armM_List ; xcdUMRL ; Current air mass flow - actual value
0x0F32 ; armM_Lsoll ; xcdUMRL ; Setpoint for EGR control
0x0F42 ; ldmP_Lsoll ; xcdUMRD ; Setpoint for turbocharger / throttle ; boost-request
0x0F45 ; ldoRG_BER ; xcdUMR1 ; Boost pressure control status
0x0F4A ; ldmGLTV ; xcdUMRE ; Turbocharger calibration
0x0F54 ; fnmWTF ; xcdUMRT ; Coolant temperature for start of injection
0x0F56 ; zmmFBsoll ; xcdUMRWR ; Start of delivery angle setpoint ; soi | start-of-injection
0x0F57 ; zmmFDsoll ; xcdUMRW ; Delivery duration angle setpoint ; doi | injection-duration
0x0F58 ; zmoCMVONHE ; xcdUMRWR ; Solenoid energisation start
0x0F59 ; zmoCMVOFHE ; xcdUMRWR ; Solenoid energisation end
0x0F5A ; zmoBPSdef1 ; xcdUMR1 ; BIP fault status cylinder 1
0x0F5B ; zmoBPSdef2 ; xcdUMR1 ; BIP fault status cylinder 2
0x0F5C ; zmoBPSdef3 ; xcdUMR1 ; BIP fault status cylinder 3
0x0F5D ; zmoBPSdef4 ; xcdUMR1 ; BIP fault status cylinder 4
0x0F5E ; zmoBPSdef5 ; xcdUMR1 ; BIP fault status cylinder 5
0x0F5F ; zmoBPSdef6 ; xcdUMR1 ; BIP fault status cylinder 6
0x0F61 ; anmLMM ; xcdUMRP ; Air mass meter analogue value
0x0F62 ; anmLDF ; xcdUMRD ; Boost / intake manifold pressure analogue value
0x0F63 ; anmADF ; xcdUMRD ; Atmospheric pressure ; ambient-pressure
0x0F65 ; anmUBATT ; xcdUMRUA ; Battery voltage ; battery-voltage
0x0F6A ; anmKMD ; xcdUMRK ; Air conditioning refrigerant pressure
0x0F70 ; dimDIGpre1 ; xcdUMR1 ; Debounced digital inputs
0x0F72 ; dimDIGpre2 ; xcdUMR1 ; Debounced digital inputs
0x0F74 ; camSTATUS0 ; xcdUMR1 ; CAN controller status
0x0F7F ; mrmSTATUS ; xcdUMR1 ; Application status
0x0F80 ; mrmM_EAKT ; xcdUMRM ; Current injection quantity ; iq
0x0F81 ; mrmM_EAG4 ; xcdUMRM ; AG4 automatic transmission intervention quantity
0x0F82 ; mrmM_ESTAR ; xcdUMRM ; Starting quantity
0x0F83 ; mrmPWGfi ; xcdUMRP ; Filtered pedal position
0x0F84 ; mrmM_EPWG ; xcdUMRM ; Requested quantity - pedal ; driver-wish
0x0F85 ; mrmM_EFGR ; xcdUMRM ; Requested quantity - cruise control
0x0F86 ; mrmM_EWUNF ; xcdUMRM ; Requested quantity - driver
0x0F87 ; mrmPWGPBM ; xcdUMRP ; Pedal back-calculated for AG4 transmission
0x0F88 ; mrmFGR_roh ; xcdUMRM ; Requested quantity cruise control - unlimited
0x0F89 ; mrmM_EMSR ; xcdUMRM ; Requested quantity engine drag torque control
0x0F8A ; mrmM_EBEGR ; xcdUMRM ; Limiting quantity ; final-limiter
0x0F8B ; mrmM_EWUN ; xcdUMRM ; Requested quantity - time synchronous
0x0F8C ; mrmM_EMOT ; xcdUMRM ; Engine torque quantity
0x0F8D ; mrmM_ELLR ; xcdUMRM ; Idle speed governor quantity
0x0F8E ; mrmM_EKORR ; xcdUMRM ; Fuel correction quantity
0x0F8F ; mrmBM_ERAU ; xcdUMRM ; Smoke limit quantity ; smoke-limiter
0x0F90 ; anmPW2 ; xcdUMRUA ; Accelerator pedal sensor supply
0x0F91 ; anmLM2 ; xcdUMRUA ; Air mass meter supply
0x0F92 ; anmLD2 ; xcdUMRUA ; Boost pressure sensor supply
0x0F93 ; anmU_REF ; xcdUMRUA ; Reference voltage U_ref analogue value
0x0F94 ; gsmGS_Pha ; xcdUMR1 ; Glow phase indication
0x0F95 ; gsmGS_t_VG ; xcdUMRZ ; Preheat time per IPO3
0x0F96 ; mrmBM_EMOM ; xcdUMRM ; Torque limiting quantity ; torque-limiter
0x0F97 ; mrmADR_SOL ; xcdUMRN ; Working speed setpoint
0x0F98 ; mrmADR_SAT ; xcdUMR1 ; Working speed governor state
0x0F99 ; mrmADRPWG2 ; xcdUMRN ; Filtered speed value from pedal
0x0F9A ; mrmF_STA1 ; xcdUMR1 ; Cruise control status 1
0x0F9B ; mrmF_STA2 ; xcdUMR1 ; Cruise control status 2
0x0F9D ; mrmKLI_LUE ; xcdUMRP ; Fan power request from air conditioning
0x0FA0 ; xcmSCHALT1 ; xcdUMR1 ; Switches 1 (0:A/C, 3:road speed sensor, 4:kickdown, 6:raised idle)
0x0FA1 ; xcmSCHALT2 ; xcdUMR1 ; Switches 2 (0:brake, 3:brake switch, 6:clutch)
0x0FA2 ; xcmSCHALT3 ; xcdUMR1 ; Switches 3 (0:brake, 1:brake switch, 2:clutch, 3:kickdown, 4:A/C, 5:road speed sensor, 6:raised idle)
0x0FB0 ; mrmM_ELD2 ; xcdUMRMD ; Quantity deviation cylinder 1 to cylinder 2
0x0FB1 ; mrmM_ELD3 ; xcdUMRMD ; Quantity deviation cylinder 1 to cylinder 3
0x0FB2 ; mrmM_ELD4 ; xcdUMRMD ; Quantity deviation cylinder 1 to cylinder 4
0x0FB3 ; mrmM_ELD5 ; xcdUMRMD ; Quantity deviation cylinder 1 to cylinder 5
0x0FB4 ; mrmM_ELD6 ; xcdUMRMD ; Quantity deviation cylinder 1 to cylinder 6
0x0FB6 ; khmGENLAST ; xcdUMRLA ; Alternator load
0x0FB7 ; khmNORAB ; xcdUMR1 ; Auxiliary heater cut-off conditions
0x0FB8 ; khmRELAIS ; xcdUMR1 ; Switching outputs
0x0FB9 ; mrmMFAVER ; xcdUMRVB ; Fuel consumption corrected for auxiliary heater
0x0FBE ; xcmFGG_GRA ; xcdUMR1 ; Speed limiter / cruise control status
0x0FBF ; mrmVERB ; xcdUMRVB ; Fuel consumption
0x0FD3 ; ehmFML2 ; xcdUMRE ; Engine mount 2
0x0FDB ; mrmF_STA3 ; xcdUMR1 ; Cruise control status 3
0x0FDC ; xcmSCHALT4 ; xcdUMR1 ; Switches 4 (0:brake, 1:brake switch, 2:clutch, 3:cruise control/ACC)
0x0FDD ; xcmSCHALT5 ; xcdUMR1 ; Switches 5 (0:ADP, 2:ADM, 3:HAN, 6:ADR, 7:ADW)
0x0FFA ; xcoStatus ; xcdUMR1 ; Immobiliser status
0x0FFC ; camRCSTAT0 ; xcdUMR1 ; CAN message status
0x0FFE ; mrmPWGPBI ; xcdUMRP ; Pedal value accounting for immobiliser status
0x1001 ; fbmRDYNES ; xcdUMR1 ; Readiness counter - low byte
0x1003 ; fbmRyBits ; xcdUMR1 ; Readiness bits indicator
0x100A ; fbmCPID1AB ; xcdUMR256 ; CARB mode 01 PID 01 data A
0x100C ; fbmCPID1CD ; xcdUMR256 ; CARB mode 01 PID 01 data B
0x1200 ; edmSperre ; xcdUMR1 ; Login lockout counter
0x1E80 ; zmoBPEwAb1 ; xcdUMRBP ; BIP deviation from expected value cylinder 1
0x1E81 ; zmoBPEwAb2 ; xcdUMRBP ; BIP deviation from expected value cylinder 2
0x1E82 ; zmoBPEwAb3 ; xcdUMRBP ; BIP deviation from expected value cylinder 3
0x1E83 ; zmoBPEwAb4 ; xcdUMRBP ; BIP deviation from expected value cylinder 4
0x1E84 ; zmoBPEwAb5 ; xcdUMRBP ; BIP deviation from expected value cylinder 5
0x1E85 ; zmoBPEwAb6 ; xcdUMRBP ; BIP deviation from expected value cylinder 6
0x1F0A ; dimKLI ; xcdUMR1 ; Air conditioning input
0x1F80 ; mroLRRI1 ; xcdUMRMD ; Smooth running control absolute quantity cylinder 1
0x1F81 ; mroLRRI2 ; xcdUMRMD ; Smooth running control absolute quantity cylinder 2
0x1F82 ; mroLRRI3 ; xcdUMRMD ; Smooth running control absolute quantity cylinder 3
0x1F83 ; mroLRRI4 ; xcdUMRMD ; Smooth running control absolute quantity cylinder 4
0x1F84 ; mroLRRI5 ; xcdUMRMD ; Smooth running control absolute quantity cylinder 5
0x1F85 ; mroLRRI6 ; xcdUMRMD ; Smooth running control absolute quantity cylinder 6
0x1F88 ; mroM_EASR ; xcdUMRM ; Traction control intervention torque
0x1F90 ; mrmEGSSTAT ; xcdUMR1 ; Automatic transmission control status
0x1F92 ; mrmASRSTAT ; xcdUMR1 ; Traction control status
0x1F94 ; mrmMSRSTAT ; xcdUMR1 ; Engine drag torque control status
0x1F96 ; ecoECO_STA ; xcdUMR1 ; ECO status
0x2050 ; mrmLDFUAGL ; xcdUMRD ; Manifold vacuum monitoring adjustment value
0x2051 ; mrmLDFUaus ; xcdUMR1 ; Manifold vacuum detection status
0x2052 ; mroLDFASTA ; xcdUMR1 ; Boost / atmospheric pressure sensor matching status
0x2108 ; mroMD_SOLL ; xcdUMRMO ; Inner engine torque
0x2161 ; phmVBSTH ; xcdUMRVB ; Consumption - high level duration
0x2F50 ; dzoNW_KWWi ; xcdUMRW ; Camshaft trigger wheel offset angle
0x2F51 ; dzoNWkorr ; xcdUMRW ; Temperature corrected camshaft / crankshaft offset angle
0x3F60 ; mrmPWG_lwo ; xcdUMRP ; Pedal value optimised for idle travel
0x4000 ; mrmASG_roh ; xcdUMR1 ; ASG transmission raw requested speed - low byte
0x4002 ; mrmASG_tsy ; xcdUMRZ ; ASG transmission synchronisation time
0x4003 ; mrmM_EASG ; xcdUMRM ; ASG transmission requested quantity
0x4004 ; mrmASGSTAT ; xcdUMR1 ; ASG transmission status bits - low byte
0x4010 ; simOEL_BEL ; xcdUMR1 ; Oil load - low byte
0x4012 ; anmOTF_VOR ; xcdUMRT ; Oil temperature substitute value
0xA10B ; mroM_EEGS ; xcdUMRM ; Quantity requested by automatic transmission
0xA10D ; anmUTF ; xcdUMRT ; Ambient temperature ; ambient-temp|outside-temp
0xA120 ; comVAR_FZG ; xcdUMR1 ; Vehicle variant message UTF
0xA202 ; edmMACHSUL ; xcdUMR1 ; Master checksum - low word
0xA20F ; edoKMZ_STA ; xcdUMR1 ; Odometer status
0xA210 ; edoKMZ_L ; xcdUMR1 ; Odometer low word - low byte
0xA212 ; edoKMZ_H ; xcdUMR1 ; Odometer high word - low byte
0xDF08 ; mroFGR_ABN ; xcdUMR1 ; Cruise control cut-off status
0xDF0E ; aroIST_5 ; xcdUMRL ; Air mass after conversion and normalisation
0xDF20 ; ehmFLDKi ; xcdUMRE ; EGR actuator 2 inverted
0xDF21 ; ehmFML1i ; xcdUMRE ; Engine mount 1 inverted
0xDF22 ; ehmFML2i ; xcdUMRE ; Engine mount 2 inverted
0xDF23 ; ehmFMILi ; xcdUMRE ; MIL lamp inverted
0xDF30 ; xcmDFLD_DK ; xcdUMRE ; Boost pressure / throttle actuator
0xE4E5 ; mrmT_SOLEE ; xcdUMR1 ; Working speed governor - ramp-up time
0xE4E6 ; mrmADR_Neo ; xcdUMRN ; Upper engagement speed threshold - variable working speed
0xE4E7 ; mrmADR_Nfe ; xcdUMRN ; Fixed working speed
0xE4E8 ; mrmCAN_KLI ; xcdUMR1 ; Air conditioning status via CAN
)RAW";
