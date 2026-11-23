#pragma once
#include <inttypes.h>

extern L2Manager L2ManagerObj;
extern StateDB DB;

namespace ScriptLogic
{
	
	struct __attribute__((packed)) CanSendRaw11_t
	{
		uint8_t opcode;
		uint16_t can_id;
		uint8_t length;
		uint8_t data[8];
	};
	
	struct __attribute__((packed)) CanSendRegVal11_t
	{
		uint8_t opcode;
		uint16_t can_id;
		uint8_t length;
		uint8_t fid;
		var_type_t type;
		reg_idx_t reg1;
		reg_idx_t reg2;
		reg_idx_t reg3;
	};

	struct __attribute__((packed)) StateReadReg_t
	{
		uint8_t opcode;
		reg_idx_t reg1;
		reg_idx_t reg2;
		uint16_t db_id;
		var_type_t type;
		uint8_t offset;
	};
	
	void TestOpcode(DrakeScriptRegisters &registers, const uint8_t *bytes, uint16_t &offset)
	{
		auto opcode = (const opcode_idx_t)bytes[0];
		
		switch(opcode)
		{
			case 0xA0:
			{
				auto obj = (const CanSendRaw11_t *) bytes;

				L2ManagerObj.Send(obj->can_id, obj->data, obj->length);

				offset += sizeof(*obj);
				break;
			}
			
			case 0xA1:
			{
				auto obj = (const CanSendRegVal11_t *) bytes;
				
				uint8_t data[8] = {};
				uint8_t idx = 0;
				
				data[idx++] = obj->fid;
				
				if(obj->reg1 != DrakeScriptRegisters::REG_DUMMY)
					idx += write_i32_fast(&data[idx], registers.RegisterGet(obj->reg1), obj->type);
				
				if(obj->reg2 != DrakeScriptRegisters::REG_DUMMY)
					idx += write_i32_fast(&data[idx], registers.RegisterGet(obj->reg2), obj->type);
				
				if(obj->reg3 != DrakeScriptRegisters::REG_DUMMY)
					idx += write_i32_fast(&data[idx], registers.RegisterGet(obj->reg3), obj->type);
				
				L2ManagerObj.Send(obj->can_id, data, obj->length);
				
				offset += sizeof(*obj);
				break;
			}

			case 0xA5:
			{
				auto obj = (const StateReadReg_t *) bytes;
				
				StateDB::db_t state = {};
				if(DB.Get(obj->db_id, state) == true)
				{
					if(obj->offset + get_type_size(obj->type) <= state.length)
					{
						registers.Register(obj->reg1) = read_i32_fast(&state.data[obj->offset], obj->type);
						registers.Register(obj->reg2) = millis() - state.time;
					}
					else
					{
						registers.Register(obj->reg2) = -2;
					}
				}
				else
				{
					registers.Register(obj->reg2) = -1;
				}
				
				offset += sizeof(*obj);
				break;
			}
		}
		
		return;
	}

};
