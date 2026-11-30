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
    node *getPrevLink(){
        return prevLink;
    }
    void setLink(node* link){
        this->link = link;
    }
    void setPrevLink(node* link){
        prevLink = link;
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
        prevLink=NULL;
    }

private:
    C data;
    node *link;
    node *prevLink;
};
template <typename C>
class LinkedList
{
public:
    LinkedList()
    {
        head_ptr = NULL;
        tail_ptr = NULL;
        numOfNodes = 0;
    }
    LinkedList(C init_data)
    {
        head_ptr = new node<C>(init_data);
        tail_ptr = head_ptr;
        numOfNodes = 1;
    }
    ~LinkedList(){
        node<C>* prevNode= head_ptr;
        node<C>* currentNode=head_ptr->getLink();
        while(currentNode!=NULL){
            prevNode=currentNode;
            currentNode=currentNode->getLink();
            delete prevNode;
        }
        head_ptr=NULL;
        tail_ptr=NULL;
        numOfNodes = 0;
    }
    void move(node<C>*& otherHead){
        node<C>* currentNode = otherHead;
        while(currentNode!=NULL){
            addTailPointer(currentNode);
            currentNode=currentNode->getLink();
            ++numOfNodes;
        }
    }
    void move(LinkedList<C>& list){
        move(list.getHeadPointer());
        delete list;
    }
    /*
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
            head_ptr->getLink()->setPrevLink(head_ptr);
        }
    }
    */
    node<C>*& getHeadPointer()
    {
        return head_ptr;
    }
    node<C>* addTailPointer(C init_data)
    {
        node<C> *newNode = new node<C>(init_data, NULL);
        if (tail_ptr != NULL){
            tail_ptr->setLink(newNode);
            tail_ptr->getLink()->setPrevLink(tail_ptr);
        }
        tail_ptr = newNode;
        if (head_ptr == NULL)
            head_ptr = tail_ptr;
        ++numOfNodes;
        return tail_ptr;
    }
    void pop_front(){
        if(head_ptr!=NULL){
            node<C>* temp = head_ptr;
            head_ptr=head_ptr->getLink();
            delete temp;
            if(head_ptr==NULL)
                tail_ptr=NULL;
            else
                head_ptr->setPrevLink(NULL);
            --numOfNodes;
        }
    }
    void erase(node<C>* handle){
        node<C>* prevNode = handle->getPrevLink();
        node<C>* nextNode = handle->getLink();
        prevNode->setLink(nextNode);
        nextNode->setPrevLink(prevNode);
        delete handle;
        --numOfNodes;
    }
    C get(node<C>* handle){
        return handle->getData();
    }
    bool isEmpty(){
        return (numOfNodes == 0);
    }
    /*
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
    */
    size_t getNumberOfNodes()
    {
        return numOfNodes;
    }
    /*
    void printPointers()
    {
        node<C> *currentNode = head_ptr;
        while (currentNode != NULL)
        {
            std::cout << "Data: " << currentNode->getData() << std::endl;
            currentNode = currentNode->getLink();
        }
    }
    */
private:
    node<C> *head_ptr;
    node<C> *tail_ptr;
    size_t numOfNodes;
};
#endif