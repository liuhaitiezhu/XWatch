#ifndef MODEL_HPP
#define MODEL_HPP

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    void tick();
    int getBacklightLevel() const;
    void setBacklightLevel(int level);
protected:
    ModelListener* modelListener;

private:
    int backlightLevel = 100;
};

#endif // MODEL_HPP
