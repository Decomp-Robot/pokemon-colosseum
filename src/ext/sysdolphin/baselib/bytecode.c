#include <sysdolphin/baselib/bytecode.h>

#include <dolphin/os.h>
#include <math.h>

#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/list.h>
#include <sysdolphin/baselib/math.h>
#include <sysdolphin/baselib/random.h>

#define DEG_TO_RAD (HSD_PI / 180.0)
#define RAD_TO_DEG (180.0 / HSD_PI)

typedef enum ByteCodeOpcode {
    BC_NOP,
    BC_RETURN,
    BC_PUSH_ARG,
    BC_BRANCH_IF,
    BC_BRANCH,
    BC_POP,
    BC_PUSH_LITERAL,
    BC_FLOAT_TO_INT,
    BC_INT_TO_FLOAT,
    BC_FLOAT_NEGATE,
    BC_INT_NEGATE,
    BC_RANDOM_BIT,
    BC_RANDOM_FLOAT,
    BC_SIN,
    BC_COS,
    BC_TAN,
    BC_ASIN,
    BC_ACOS,
    BC_ATAN,
    BC_LOG,
    BC_EXP,
    BC_FLOAT_ABS,
    BC_SQRT,
    BC_FLOAT_ADD,
    BC_FLOAT_SUB,
    BC_FLOAT_MUL,
    BC_FLOAT_DIV,
    BC_FLOAT_MOD,
    BC_INT_ADD,
    BC_INT_SUB,
    BC_INT_MUL,
    BC_INT_DIV,
    BC_INT_MOD,
    BC_POW,
    BC_FLOAT_MIN,
    BC_FLOAT_MAX,
    BC_INT_MIN,
    BC_INT_MAX,
    BC_ATAN2,
    BC_RANDOM_RANGE,
    BC_INT_ABS,
    BC_INT_LT,
    BC_INT_GT,
    BC_INT_LE,
    BC_INT_GE,
    BC_INT_EQ,
    BC_INT_NE,
    BC_LOGICAL_AND,
    BC_LOGICAL_OR,
    BC_LOGICAL_NOT,
    BC_LOGICAL_XOR,
    BC_FLOAT_LT,
    BC_FLOAT_GT,
    BC_FLOAT_LE,
    BC_FLOAT_GE,
    BC_FLOAT_EQ,
    BC_FLOAT_NE,
    BC_BIT_AND,
    BC_BIT_OR,
    BC_BIT_XOR,
    BC_PICK,
    BC_UNIMPLEMENTED = 255
} ByteCodeOpcode;

typedef union ByteCodeValue {
    void* bits;
    s32 integer;
    f32 real;
} ByteCodeValue;

#define STACK_VALUE(node) (*(ByteCodeValue*) &(node)->data)

#define ASSERT_BINARY(stack, line) \
    (HSD_ASSERT(line, stack), HSD_ASSERT(line, stack->next))

static inline f64 RefineInverseSqrt(f64 x, f64 estimate)
{
    return 0.5 * estimate * (3.0 - estimate * estimate * x);
}

static inline f32 SquareRoot(f32 x)
{
    f32 result = x;
    if (x > 0.0f) {
        f64 estimate = __frsqrte(x);
        estimate = RefineInverseSqrt(x, estimate);
        estimate = RefineInverseSqrt(x, estimate);
        estimate = RefineInverseSqrt(x, estimate);
        result = x * estimate;
    } else if (x < 0.0) {
        result = quiet_nan[0];
    } else if (HSD_ClassifyFloat(x) == FP_NAN) {
        result = quiet_nan[0];
    }
    return result;
}

f32 HSD_EvalBytecode(u8* bytecode, const f32* args, s32 nb_args)
{
    HSD_SList* stack = NULL;
    HSD_SList* entry;
    u32 depth;
    u8 opcode;
    s32 nb_imm = 0;
    u32 operand;
    ByteCodeValue result, top;
    f32 float_lhs, radians;
    s32 int_lhs, int_rhs;

    if (bytecode == NULL) {
        return 0.0f;
    }

    while (1) {
        if (nb_imm > 0) {
            nb_imm--;
            operand = (operand << 8) | *bytecode++;
            if (nb_imm != 0) {
                continue;
            }

            switch (opcode) {
            case BC_PUSH_ARG:
                HSD_ASSERT(281, operand < nb_args);
                stack = HSD_SListPrepend(stack,
                    ((const ByteCodeValue*) &args[operand])->bits);
                break;
            case BC_POP:
                for (depth = 0; depth < operand; depth++) {
                    stack = HSD_SListRemove(stack);
                }
                break;
            case BC_PICK:
                entry = stack;
                depth = 0;
                while (entry != NULL && depth < operand) {
                    entry = entry->next;
                    depth++;
                }
                if (entry == NULL) {
                    OSReport("specified stack doesn't exist (%d).\n", operand);
                    HSD_ERR(299, "");
                } else {
                    stack = HSD_SListPrepend(stack, entry->data);
                }
                break;
            case BC_BRANCH_IF:
                HSD_ASSERT(307, stack);
                if (STACK_VALUE(stack).integer != 0) {
                    bytecode += operand;
                }
                stack = HSD_SListRemove(stack);
                break;
            case BC_BRANCH:
                bytecode += operand;
                break;
            case BC_PUSH_LITERAL:
                stack = HSD_SListPrepend(stack, (void*) operand);
                break;
            case BC_UNIMPLEMENTED:
                HSD_ERR(323, "not yet implemented.\n");
                /* fall through */
            default:
                HSD_ERR(326, "unexpected byte code.\n");
                break;
            }
            continue;
        }

        opcode = *bytecode++;
        switch (opcode) {
        case BC_NOP:
            break;
        case BC_RETURN:
            HSD_ASSERT(339, stack);
            top.real = STACK_VALUE(stack).real;
            while (stack != NULL) {
                stack = HSD_SListRemove(stack);
            }
            return top.real;
        case BC_POP:
        case BC_PICK:
        case BC_UNIMPLEMENTED:
            nb_imm = 1;
            operand = 0;
            break;
        case BC_PUSH_ARG:
        case BC_BRANCH_IF:
        case BC_BRANCH:
            nb_imm = 2;
            operand = 0;
            break;
        case BC_PUSH_LITERAL:
            nb_imm = 4;
            operand = 0;
            break;
        case BC_FLOAT_TO_INT:
            HSD_ASSERT(376, stack);
            float_lhs = STACK_VALUE(stack).real;
            STACK_VALUE(stack).integer = float_lhs;
            break;
        case BC_INT_TO_FLOAT:
            HSD_ASSERT(381, stack);
            int_lhs = STACK_VALUE(stack).integer;
            result.real = int_lhs;
            stack->data = result.bits;
            break;
        case BC_FLOAT_NEGATE:
            HSD_ASSERT(387, stack);
            float_lhs = STACK_VALUE(stack).real;
            result.real = -float_lhs;
            stack->data = result.bits;
            break;
        case BC_INT_NEGATE:
            HSD_ASSERT(393, stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = -int_lhs;
            break;
        case BC_RANDOM_BIT:
            HSD_ASSERT(399, stack);
            STACK_VALUE(stack).integer = HSD_RandI(2);
            break;
        case BC_RANDOM_FLOAT:
            HSD_ASSERT(405, stack);
            result.real = HSD_RandF();
            stack->data = result.bits;
            break;
        case BC_SIN:
            HSD_ASSERT(411, stack);
            float_lhs = STACK_VALUE(stack).real;
            radians = DEG_TO_RAD * float_lhs;
            result.real = sin(radians);
            stack->data = result.bits;
            break;
        case BC_COS:
            HSD_ASSERT(417, stack);
            float_lhs = STACK_VALUE(stack).real;
            radians = DEG_TO_RAD * float_lhs;
            result.real = cos(radians);
            stack->data = result.bits;
            break;
        case BC_TAN:
            HSD_ASSERT(423, stack);
            float_lhs = STACK_VALUE(stack).real;
            radians = DEG_TO_RAD * float_lhs;
            result.real = tan(radians);
            stack->data = result.bits;
            break;
        case BC_ASIN:
            HSD_ASSERT(429, stack);
            radians = asin(STACK_VALUE(stack).real);
            result.real = RAD_TO_DEG * radians;
            stack->data = result.bits;
            break;
        case BC_ACOS:
            HSD_ASSERT(435, stack);
            radians = acos(STACK_VALUE(stack).real);
            result.real = RAD_TO_DEG * radians;
            stack->data = result.bits;
            break;
        case BC_ATAN:
            HSD_ASSERT(441, stack);
            radians = atan(STACK_VALUE(stack).real);
            result.real = RAD_TO_DEG * radians;
            stack->data = result.bits;
            break;
        case BC_LOG:
            HSD_ASSERT(447, stack);
            result.real = log(STACK_VALUE(stack).real);
            stack->data = result.bits;
            break;
        case BC_EXP:
            HSD_ASSERT(453, stack);
            result.real = exp(STACK_VALUE(stack).real);
            stack->data = result.bits;
            break;
        case BC_FLOAT_ABS:
            HSD_ASSERT(459, stack);
            float_lhs = STACK_VALUE(stack).real;
            if (float_lhs < 0.0f) {
                result.real = -float_lhs;
                stack->data = result.bits;
            }
            break;
        case BC_INT_ABS:
            HSD_ASSERT(467, stack);
            int_lhs = STACK_VALUE(stack).integer;
            if (int_lhs < 0) {
                STACK_VALUE(stack).integer = -int_lhs;
            }
            break;
        case BC_SQRT:
            HSD_ASSERT(474, stack);
            float_lhs = STACK_VALUE(stack).real;
            result.real = SquareRoot(float_lhs);
            stack->data = result.bits;
            break;
        case BC_LOGICAL_NOT:
            HSD_ASSERT(480, stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = !int_lhs;
            break;
        case BC_FLOAT_ADD:
            ASSERT_BINARY(stack, 501);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            result.real = STACK_VALUE(stack).real + top.real;
            stack->data = result.bits;
            break;
        case BC_FLOAT_SUB:
            ASSERT_BINARY(stack, 507);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            result.real = STACK_VALUE(stack).real - top.real;
            stack->data = result.bits;
            break;
        case BC_FLOAT_MUL:
            ASSERT_BINARY(stack, 513);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            result.real = STACK_VALUE(stack).real * top.real;
            stack->data = result.bits;
            break;
        case BC_FLOAT_DIV:
            ASSERT_BINARY(stack, 519);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            result.real = STACK_VALUE(stack).real / top.real;
            stack->data = result.bits;
            break;
        case BC_FLOAT_MOD:
            ASSERT_BINARY(stack, 525);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            float_lhs = STACK_VALUE(stack).real;
            result.real = fmod(float_lhs, top.real);
            stack->data = result.bits;
            break;
        case BC_INT_ADD:
            ASSERT_BINARY(stack, 531);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs + int_rhs;
            break;
        case BC_INT_SUB:
            ASSERT_BINARY(stack, 536);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs - int_rhs;
            break;
        case BC_INT_MUL:
            ASSERT_BINARY(stack, 541);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs * int_rhs;
            break;
        case BC_INT_DIV:
            ASSERT_BINARY(stack, 546);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs / int_rhs;
            break;
        case BC_INT_MOD:
            ASSERT_BINARY(stack, 551);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs % int_rhs;
            break;
        case BC_POW:
            ASSERT_BINARY(stack, 556);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            result.real = pow(STACK_VALUE(stack).real, top.real);
            stack->data = result.bits;
            break;
        case BC_FLOAT_MIN:
            ASSERT_BINARY(stack, 562);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            if (STACK_VALUE(stack).real > top.real) {
                stack->data = top.bits;
            }
            break;
        case BC_FLOAT_MAX:
            ASSERT_BINARY(stack, 569);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            if (STACK_VALUE(stack).real < top.real) {
                stack->data = top.bits;
            }
            break;
        case BC_INT_MIN:
            ASSERT_BINARY(stack, 576);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            if (int_lhs > int_rhs) {
                STACK_VALUE(stack).integer = int_rhs;
            }
            break;
        case BC_INT_MAX:
            ASSERT_BINARY(stack, 583);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            if (int_lhs < int_rhs) {
                STACK_VALUE(stack).integer = int_rhs;
            }
            break;
        case BC_ATAN2: {
            f32 angle;
            f32 x;

            ASSERT_BINARY(stack, 590);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            x = top.real;
            float_lhs = STACK_VALUE(stack).real;
            if (x == 0.0f) {
                if (float_lhs >= 0.0f) {
                    angle = HSD_PI / 2.0;
                } else {
                    angle = -HSD_PI / 2.0;
                }
            } else {
                angle = atan2(float_lhs, x);
            }
            result.real = RAD_TO_DEG * angle;
            stack->data = result.bits;
            break;
        }
        case BC_FLOAT_LT:
            ASSERT_BINARY(stack, 596);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            float_lhs = STACK_VALUE(stack).real;
            STACK_VALUE(stack).integer = (float_lhs < top.real);
            break;
        case BC_FLOAT_GT:
            ASSERT_BINARY(stack, 601);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            float_lhs = STACK_VALUE(stack).real;
            STACK_VALUE(stack).integer = (float_lhs > top.real);
            break;
        case BC_FLOAT_LE:
            ASSERT_BINARY(stack, 606);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            STACK_VALUE(stack).integer = (STACK_VALUE(stack).real <= top.real);
            break;
        case BC_FLOAT_GE:
            ASSERT_BINARY(stack, 611);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            float_lhs = STACK_VALUE(stack).real;
            STACK_VALUE(stack).integer = (float_lhs >= top.real);
            break;
        case BC_FLOAT_EQ:
            ASSERT_BINARY(stack, 616);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            float_lhs = STACK_VALUE(stack).real;
            STACK_VALUE(stack).integer = (float_lhs == top.real);
            break;
        case BC_FLOAT_NE:
            ASSERT_BINARY(stack, 621);
            top.real = STACK_VALUE(stack).real;
            stack = HSD_SListRemove(stack);
            float_lhs = STACK_VALUE(stack).real;
            STACK_VALUE(stack).integer = (float_lhs != top.real);
            break;
        case BC_INT_LT:
            ASSERT_BINARY(stack, 626);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs < int_rhs);
            break;
        case BC_INT_GT:
            ASSERT_BINARY(stack, 631);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs > int_rhs);
            break;
        case BC_INT_LE:
            ASSERT_BINARY(stack, 636);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs <= int_rhs);
            break;
        case BC_INT_GE:
            ASSERT_BINARY(stack, 641);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs >= int_rhs);
            break;
        case BC_INT_EQ:
            ASSERT_BINARY(stack, 646);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs == int_rhs);
            break;
        case BC_INT_NE:
            ASSERT_BINARY(stack, 651);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs != int_rhs);
            break;
        case BC_LOGICAL_AND:
            ASSERT_BINARY(stack, 656);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs != 0 && int_rhs != 0);
            break;
        case BC_LOGICAL_OR:
            ASSERT_BINARY(stack, 661);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs != 0 || int_rhs != 0);
            break;
        case BC_LOGICAL_XOR:
            ASSERT_BINARY(stack, 666);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = (int_lhs == 0 && int_rhs != 0) ||
                                         (int_lhs != 0 && int_rhs == 0);
            break;
        case BC_BIT_AND:
            ASSERT_BINARY(stack, 671);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs & int_rhs;
            break;
        case BC_BIT_OR:
            ASSERT_BINARY(stack, 676);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs | int_rhs;
            break;
        case BC_BIT_XOR:
            ASSERT_BINARY(stack, 681);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs ^ int_rhs;
            break;
        case BC_RANDOM_RANGE:
            ASSERT_BINARY(stack, 687);
            int_rhs = STACK_VALUE(stack).integer;
            stack = HSD_SListRemove(stack);
            int_lhs = STACK_VALUE(stack).integer;
            STACK_VALUE(stack).integer = int_lhs + HSD_RandI(int_rhs - int_lhs + 1);
            break;
        default:
            OSReport("unexpected opcode 0x%x.\n", opcode);
            HSD_ERR(693, "");
            break;
        }
    }
}
