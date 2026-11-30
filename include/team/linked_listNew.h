#ifndef LINKED_LIST_H
#define LINKED_LIST_H
#include <iostream>
#include <cstddef>
template <typename C>
class node
{
public:
    node(C init_data, node *link)
    {
        data = init_data;
        this->link = link;
    }
    node(C init_data)
    {
        data = init_data;
        this->link = NULL;
    }
    node()
    {
        data = NULL;
        this->data = NULL;
    }
    node *getLink()
    {
        return link;
    }
    void setLink(node* link){
        this->link = link;
    }
    void setData(C data){
        this->data = data;
    }
    C getData()
    {
        return data;
    }
    ~node()
    {
        link = NULL;
    }

private:
    C data;
    node *link;
};
template <typename C>
class LinkedList
{
public:
    LinkedList()
    {
        head_ptr = NULL;
        tail_ptr = NULL;
    }
    LinkedList(C init_data)
    {
        head_ptr = new node<C>(init_data);
        tail_ptr = head_ptr;
    }
    ~LinkedList(){
        head_ptr=NULL;
        tail_ptr=NULL;
    }
    void addHeadPointer(C init_data)
    {
        if (head_ptr == NULL)
        {
            node<C> *newNode = new node<C>(init_data, NULL);
            head_ptr = newNode;
            tail_ptr = newNode;
        }
        else
        {
            head_ptr = new node<C>(init_data, head_ptr);
        }
    }
    node<C> *getHeadPointer()
    {
        return head_ptr;
    }
    void addTailPointer(C init_data)
    {
        node<C> *newNode = new node<C>(init_data, NULL);
        if (tail_ptr != NULL)
            tail_ptr->setLink(newNode);
        tail_ptr = newNode;
        if (head_ptr == NULL)
            head_ptr = tail_ptr;
    }
    void deletePointer(C theData)
    {
        node<C> *currentNode = head_ptr;
        while (currentNode != NULL)
        {
            if (currentNode->getData() == theData)
            {
                if (currentNode == head_ptr)
                {
                    head_ptr = head_ptr->getLink();
                    delete currentNode;
                    if(head_ptr==NULL)
                        tail_ptr=NULL;
                    break;
                }
            }
            if (currentNode->getLink() != NULL && currentNode->getLink()->getData() == theData)
            {
                node<C> *deleteNode = currentNode->getLink();
                currentNode->setLink(currentNode->getLink()->getLink());
                delete deleteNode;
                if (currentNode->getLink() == NULL)
                    tail_ptr = currentNode;
                break;
            }
            currentNode = currentNode->getLink();
        }
    }
    node<C> *getPointer(C theData)
    {
        node<C> *currentNode = head_ptr;
        while (currentNode != NULL)
        {
            if (currentNode->getData() == theData)
                return currentNode;
            currentNode = currentNode->getLink();
        }
        return NULL;
    }
    size_t getNumberOfNodes()
    {
        node<C> *currentNode = head_ptr;
        size_t count = 0;
        while (currentNode != NULL)
        {
            ++count;
            currentNode = currentNode->getLink();
        }
        return count;
    }
    void printPointers()
    {
        node<C> *currentNode = head_ptr;
        while (currentNode != NULL)
        {
            std::cout << "Data: " << currentNode->getData() << std::endl;
            currentNode = currentNode->getLink();
        }
    }

private:
    node<C> *head_ptr;
    node<C> *tail_ptr;
};
#endif